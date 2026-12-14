"""Publish dev to main on GitHub (no gh CLI on this PC): open, then merge, a pull request.

    python tools/github_pr.py open "Title" body.md   # prints the PR URL
    python tools/github_pr.py merge 3                 # merges PR #3

Uses the GitHub token Git Credential Manager already holds (never printed).
Refuses to open a PR whose dev branch is not a production build (instrumentation
line of four.yaml commented out), since main only receives production firmware.
"""
import json
import subprocess
import sys
import urllib.error
import urllib.request

REPO = "echauvet/gaggenau-oven"


def token() -> str:
    out = subprocess.run(["git", "credential", "fill"], input="protocol=https\nhost=github.com\n\n",
                         capture_output=True, text=True, check=True).stdout
    return dict(l.split("=", 1) for l in out.splitlines() if "=" in l)["password"]


def api(method: str, path: str, data: dict | None) -> dict:
    req = urllib.request.Request(
        f"https://api.github.com/repos/{REPO}/{path}", method=method,
        data=None if data is None else json.dumps(data).encode(),
        headers={"Authorization": "Bearer " + token(), "Accept": "application/vnd.github+json",
                 "User-Agent": "gaggenau-oven-tools"})
    try:
        with urllib.request.urlopen(req) as r:
            return json.load(r)
    except urllib.error.HTTPError as e:
        sys.exit(f"GitHub {e.code}: {e.read().decode()[:400]}")


def production_dev() -> bool:
    yaml = subprocess.run(["git", "show", "origin/dev:four.yaml"], capture_output=True,
                          text=True, encoding="utf-8", check=True).stdout
    return "\npackages: {}\n" in yaml


def main() -> None:
    if len(sys.argv) == 4 and sys.argv[1] == "open":
        subprocess.run(["git", "fetch", "-q", "origin"], check=True)
        if not production_dev():
            sys.exit("origin/dev is not a production build (packages: {} expected)")
        body = open(sys.argv[3], encoding="utf-8").read()
        print(api("POST", "pulls", {"title": sys.argv[2], "head": "dev", "base": "main",
                                    "body": body})["html_url"])
    elif len(sys.argv) == 3 and sys.argv[1] == "merge":
        n = int(sys.argv[2])
        pr = api("GET", f"pulls/{n}", None)
        if pr["head"]["ref"] != "dev" or pr["base"]["ref"] != "main":
            sys.exit(f"PR #{n} is not dev -> main")
        subprocess.run(["git", "fetch", "-q", "origin"], check=True)
        dev_sha = subprocess.run(["git", "rev-parse", "origin/dev"], capture_output=True,
                                 text=True, check=True).stdout.strip()
        if pr["head"]["sha"] != dev_sha or not production_dev():
            sys.exit("origin/dev changed or is not a production build: not merged")
        # sha: GitHub refuses the merge if dev moved after this check
        r = api("PUT", f"pulls/{n}/merge", {"merge_method": "merge", "sha": dev_sha})
        print(r.get("message"), r.get("sha"))
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
