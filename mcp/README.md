# Oven MCP server

Lets an AI assistant (Claude Code, Claude Desktop or any
[MCP](https://modelcontextprotocol.io) client) read and drive the oven through
its ESPHome native API, the same API Home Assistant uses.

## Tools

| Tool | What it does |
|---|---|
| `oven_status` | State, temperature, setpoint, time remaining, power, energy, Bluetooth probes |
| `list_entities` | Every entity with its type, value, and range or options |
| `set_setpoint` | Target temperature, kept within the oven's limits |
| `set_timer` | Cooking timer in minutes (counts once the oven is hot) |
| `set_elements` | Bottom heat and / or grill besides convection |
| `start_oven` | Starts heating, **only with `confirm=true`**; optional setpoint and timer |
| `stop_oven` | Stops heating, always allowed |
| `set_entity` | Any entity by name; heating, restart, reset and real-relay settings need `confirm=true` |

The oven's original thermostat stays in series and in charge whatever the AI asks.

## Setup

```bash
pip install -r mcp/requirements.txt
```

Claude Code (`.mcp.json` at the root of the repository, or `claude mcp add`):

```json
{
  "mcpServers": {
    "gaggenau-oven": {
      "command": "python",
      "args": ["mcp/oven_mcp.py"],
      "env": { "OVEN_HOST": "four-g.local" }
    }
  }
}
```

Claude Desktop: the same entry in `claude_desktop_config.json`, with the full
path to `oven_mcp.py`.

| Variable | Default | Meaning |
|---|---|---|
| `OVEN_HOST` | `four-g.local` | address of the oven |
| `OVEN_PORT` | `6053` | ESPHome API port |
| `OVEN_API_KEY` | none | API encryption key, if the firmware sets one |

## HTTP / HTTPS mode (local network)

For assistants that reach MCP servers over the network instead of starting
them, the server can listen on HTTP or HTTPS (streamable HTTP, path `/mcp`):

```bash
export OVEN_MCP_TOKEN="$(python -c 'import secrets; print(secrets.token_urlsafe(24))')"
python mcp/oven_mcp.py --https      # or --http
```

- **Token required**: the server refuses to start without `OVEN_MCP_TOKEN`
  (16 characters at least); clients send `Authorization: Bearer <token>`
  (401 otherwise).
- **Local network only**: requests from a public address get 403; private,
  loopback and link-local addresses (IPv4 and IPv6) pass.
- **HTTPS**: with `OVEN_MCP_CERT` / `OVEN_MCP_KEY` (PEM files), or else a
  self-signed certificate made once in `mcp/certs/` (not in git) for this
  computer's name and local addresses; clients must trust it.

| Variable | Default | Meaning |
|---|---|---|
| `OVEN_MCP_TOKEN` | none (required) | shared secret of the clients |
| `OVEN_MCP_BIND` | `0.0.0.0` | listening address |
| `OVEN_MCP_PORT` | `8765` | listening port |
| `OVEN_MCP_CERT`, `OVEN_MCP_KEY` | self-signed | TLS certificate and key |

Reaching it from the Internet (for web assistants) is not provided: it would
need a secure tunnel and is left to the owner's decision.

## Example

> "Preheat the oven to 200 °C with bottom heat, and tell me when the probe
> reaches 65 °C."

The assistant calls `set_elements(bottom=true)`, `start_oven(confirm=true,
setpoint=200)`, then `oven_status` to follow the probe.
