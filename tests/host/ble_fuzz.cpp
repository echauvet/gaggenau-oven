// Host fuzz test of the Bluetooth decoders: random and damaged frames, as any
// neighbour's device can send them. Built and run by tests/ble_fuzz.py, which
// extracts the namespaces ble_adv and ble_learn from firmware/bt/ble_scan.h.
// Every frame ends exactly at a forbidden memory page: reading one byte too
// far stops the program at once.
#include <sys/mman.h>
#include <unistd.h>
#include <strings.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
using std::isnan;

#include "ble_extract.h"

static int failures = 0;
#define CHECK(cond, ...) \
  do { if (!(cond)) { failures++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static uint8_t *page_end;   // first forbidden byte

static const uint8_t *place(const uint8_t *src, size_t n) {
  if (n) memcpy(page_end - n, src, n);
  return page_end - n;
}
static bool near(float a, float b) { return fabsf(a - b) < 0.011f; }

static void known_frames() {
  using namespace ble_adv;
  Reading r;
  const uint8_t v2[] = {0x40, 0x01, 0x4B, 0x02, 0xCA, 0x09, 0x03, 0xBF, 0x13};   // example of the BTHome site
  CHECK(decode(0xFCD2, place(v2, sizeof v2), sizeof v2, r) && near(r.temp, 25.06f) && near(r.hum, 50.55f) &&
        near(r.bat, 75), "BTHome v2: %f %f %f", r.temp, r.hum, r.bat);
  const uint8_t v1[] = {0x23, 0x02, 0xC4, 0x09, 0x03, 0x03, 0xBF, 0x13};
  CHECK(decode(0x181C, place(v1, sizeof v1), sizeof v1, r) && near(r.temp, 25.0f) && near(r.hum, 50.55f),
        "BTHome v1: %f %f", r.temp, r.hum);
  const uint8_t pvvx[15] = {1, 2, 3, 4, 5, 6, 0x18, 0xFC, 0x88, 0x13, 0, 0, 88, 1, 0};   // -10.00 °C, 50 %
  CHECK(decode(0x181A, place(pvvx, 15), 15, r) && near(r.temp, -10.0f) && near(r.hum, 50.0f) && near(r.bat, 88),
        "pvvx: %f %f %f", r.temp, r.hum, r.bat);
  const uint8_t atc[13] = {1, 2, 3, 4, 5, 6, 0x00, 0xD5, 45, 77, 0, 0, 0};
  CHECK(decode(0x181A, place(atc, 13), 13, r) && near(r.temp, 21.3f) && near(r.hum, 45), "ATC1441: %f", r.temp);
  const uint8_t enc[] = {0x41, 0x02, 0xCA, 0x09};
  CHECK(!decode(0xFCD2, place(enc, 4), 4, r), "encrypted BTHome accepted");
  // iBBQ: address, then 21.0 °C and an unplugged probe
  const uint64_t mac = 0xA4C138323ACCULL;
  const uint8_t bbq[] = {0xA4, 0xC1, 0x38, 0x32, 0x3A, 0xCC, 0xD2, 0x00, 0xF6, 0xFF};
  CHECK(decode_mfr(0, place(bbq, sizeof bbq), sizeof bbq, mac, r) && near(r.temp, 21.0f) && isnan(r.temp2),
        "iBBQ: %f %f", r.temp, r.temp2);
  CHECK(!decode_mfr(0, place(bbq, sizeof bbq), sizeof bbq, mac ^ 1, r), "iBBQ of another address accepted");
  // K1: 20.5 °C at the tip (comment of k1_adv)
  const uint8_t k1[] = {0x07, 0x22, 0x05, 0xE1, 0xCD, 0x00, 0xDF, 0x00, 0xF7, 0x00};
  CHECK(k1_adv(0x2220, place(k1, sizeof k1), sizeof k1, 0x2022072205E1ULL), "K1 not recognized");
  CHECK(!k1_adv(0x2220, place(k1, 9), 9, 0x2022072205E1ULL), "short K1 frame accepted");
}

// An unknown probe warming up: its two temperatures must be found
static void learns_a_probe() {
  static ble_learn::Learner l;
  l.reset();
  std::mt19937 g(1);
  float tip = 20.5f, amb = 22.0f;
  for (int k = 0; k < 60; k++) {
    tip += (g() % 5) * 0.1f;
    amb += (g() % 7) * 0.1f - 0.1f;
    int16_t a = lroundf(tip * 10), b = lroundf(amb * 10);
    uint8_t f[8] = {(uint8_t) a, (uint8_t) (a >> 8), (uint8_t) b, (uint8_t) (b >> 8), 0, 0, 0, 0};
    l.feed(7, place(f, 8), 8);
    if (k > 40) CHECK(near(l.value(0, 7, place(f, 8), 8), a / 10.0f) && near(l.value(1, 7, place(f, 8), 8), b / 10.0f),
                      "learned %f %f, sent %f %f", l.value(0, 7, place(f, 8), 8), l.value(1, 7, place(f, 8), 8), a / 10.0f, b / 10.0f);
  }
}

static void fuzz(uint32_t seed, long rounds) {
  using namespace ble_adv;
  std::mt19937 g(seed);
  static ble_learn::Learner l;
  const uint16_t uuids[] = {0xFE2C, 0x181C, 0xFCD2, 0x181A, 0xFE95};
  const uint8_t starts[] = {0x40, 0x23, 0x50, 0x70, 0x30, 0x02};
  uint8_t f[64];
  for (long k = 0; k < rounds; k++) {
    size_t n = g() % 8 ? g() % 32 : g() % 65;
    for (size_t i = 0; i < n; i++) f[i] = g();
    if (n && g() % 2) f[0] = starts[g() % 6];
    if (g() % 4 == 0) for (size_t i = 1; i < n; i += 1 + g() % 4) f[i] = g() % 0x62;   // likely object ids
    uint64_t mac = (uint64_t) g() << 16 ^ g();
    if (g() % 3 == 0 && n >= 6) for (int i = 0; i < 6; i++) f[i] = mac >> (8 * (5 - i));
    const uint8_t *d = place(f, n);
    Reading r;
    if (decode(g() % 8 ? uuids[g() % 5] : g(), d, n, r)) {
      CHECK(isnan(r.temp) || (r.temp >= -60 && r.temp <= 150), "temperature %f shown", r.temp);
      CHECK(isnan(r.hum) || (r.hum >= 0 && r.hum <= 100), "humidity %f shown", r.hum);
      CHECK(isnan(r.bat) || (r.bat >= 0 && r.bat <= 127), "battery %f shown", r.bat);
      CHECK(r.fmt != nullptr, "no format");
    }
    uint16_t company = g() % 3 == 0 ? 0 : g() % 2 ? 0x09C7 : g();
    if (decode_mfr(company, d, n, mac, r))
      for (float t : {r.temp, r.temp2}) CHECK(isnan(t) || (t > -20 && t <= 320), "probe temperature %f shown", t);
    CHECK(mac_prefix_len(g() % 2 ? -1 : (int) company, d, n, mac) <= n, "address longer than the frame");
    k1_adv(company, d, n, mac);
    plant_sensor("", 0xFE95, d, n);
    if (k % 500 == 0) l.reset();
    uint32_t id = g() % 6;
    l.feed(id + 1, d, n);
    for (int v = 0; v < 2; v++) {
      float t = l.value(v, id + 1, d, n);
      (void) t;
    }
    float b = l.battery(id + 1, d, n);
    CHECK(isnan(b) || (b >= 0 && b <= 255), "learned battery %f", b);
    if (failures > 10) return;
  }
}

int main(int argc, char **argv) {
  long page = sysconf(_SC_PAGESIZE);
  uint8_t *m = (uint8_t *) mmap(nullptr, 2 * page, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (m == MAP_FAILED || mprotect(m + page, page, PROT_NONE) != 0) return 2;
  page_end = m + page;
  known_frames();
  learns_a_probe();
  fuzz(argc > 1 ? atoi(argv[1]) : 1, argc > 2 ? atol(argv[2]) : 100000);
  return failures ? 1 : 0;
}
