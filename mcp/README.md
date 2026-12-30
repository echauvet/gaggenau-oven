# Oven MCP server

Lets an AI assistant (Claude, Gemini CLI, GitHub Copilot or any
[MCP](https://modelcontextprotocol.io) client) read and drive the oven through
its ESPHome native API, the same API Home Assistant uses.

## Tools

| Tool | What it does |
|---|---|
| `oven_status` | State, temperature, setpoint, time remaining, power, energy, Bluetooth probes |
| `list_entities` | Every entity with its type, value, and range or options |
| `set_setpoint` | Target temperature, kept within the oven's limits |
| `set_timer` | Cooking timer in minutes (counts once the oven is hot) |
| `set_elements` | Bottom heat and / or grill (convection is switched on the oven's screen only); changing real relay outputs during active real-mode cooking needs `confirm=true` |
| `start_oven` | Starts heating, **only with `confirm=true`**; optional setpoint and timer |
| `stop_oven` | Stops heating, always allowed |
| `set_entity` | Any entity by name; heating, restart and reset need `confirm=true`; real relay output changes during active real-mode cooking do too |
| `notify` | Reminder on the screen, now or in up to 24 h ("Turn the chicken over" in 20 min): confirmed on the oven, then shown with the ring until a touch; optional picture at its right (`image`: emoji, image URL, data: URI or local file; animated GIF kept); never acts on the oven |
| `cancel_notifications` | Drops every pending reminder |

The oven's original thermostat stays in series and in charge whatever the AI asks.

## Setup

```bash
pip install -r mcp/requirements.txt
```

Then declare the server in the assistant: see
[Connecting an assistant](#connecting-an-assistant).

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

## Connecting an assistant

Two ways, whatever the assistant:

- **Local (stdio)**: the assistant starts `oven_mcp.py` itself. The Python it
  runs needs `mcp/requirements.txt`. Give the full path of the script.
- **Network**: the server runs on its own (`--http` or `--https`, see above)
  and the assistant connects to `http(s)://<computer>:8765/mcp` with the
  token in an `Authorization: Bearer` header.

Below, replace `/path/to/gaggenau-oven` with where the repository is.

### Claude Code

Nothing to do in this repository: `.mcp.json` at its root declares the server.
Elsewhere: `claude mcp add gaggenau-oven -e OVEN_HOST=four-g.local -- python /path/to/gaggenau-oven/mcp/oven_mcp.py`.

### Claude Desktop

In `claude_desktop_config.json` (Windows: `%APPDATA%\Claude\`, macOS:
`~/Library/Application Support/Claude/`), then restart the app:

```json
{
  "mcpServers": {
    "gaggenau-oven": {
      "command": "python",
      "args": ["/path/to/gaggenau-oven/mcp/oven_mcp.py"],
      "env": { "OVEN_HOST": "four-g.local" }
    }
  }
}
```

### Gemini CLI

Install Gemini CLI if needed (`npm install -g @google/gemini-cli`). Install
the server dependencies from the repository root:

```powershell
python -m pip install --user -r mcp\requirements.txt
```

On Windows, edit `%USERPROFILE%\.gemini\settings.json` (create the file or
merge this entry into its existing JSON). Use the full path to the repository;
JSON paths use doubled backslashes:

```json
{
  "mcpServers": {
    "gaggenau-oven": {
      "command": "python",
      "args": ["C:\\path\\to\\gaggenau-oven\\mcp\\oven_mcp.py"],
      "env": { "OVEN_HOST": "four-g.local" }
    }
  }
}
```

The `python` command must point to an interpreter where the requirements above
are installed. If needed, use its full path as `command`. On macOS or Linux,
put the same `mcpServers` entry in `~/.gemini/settings.json`, changing the
script path to the repository's full path.

The computer running Gemini CLI must be able to resolve `four-g.local` and
reach the oven on the local network. Alternatively, run the server in HTTP
mode and configure a network connection with its bearer token:

```json
{
  "mcpServers": {
    "gaggenau-oven": {
      "httpUrl": "http://192.168.1.20:8765/mcp",
      "headers": { "Authorization": "Bearer <token>" }
    }
  }
}
```

Restart Gemini CLI if it was already running; `/mcp` lists the server and its
tools. Gemini web cannot connect directly to this local-only server.

### GitHub Copilot (VS Code)

In `.vscode/mcp.json` of the workspace, then Copilot Chat in **Agent** mode
(the tools show under the tools button):

```json
{
  "servers": {
    "gaggenau-oven": {
      "type": "stdio",
      "command": "python",
      "args": ["${workspaceFolder}/mcp/oven_mcp.py"],
      "env": { "OVEN_HOST": "four-g.local" }
    }
  }
}
```

Over the network, VS Code asks for the token once and keeps it as a secret:

```json
{
  "inputs": [
    { "id": "oven-token", "type": "promptString", "description": "Oven MCP token", "password": true }
  ],
  "servers": {
    "gaggenau-oven": {
      "type": "http",
      "url": "http://192.168.1.20:8765/mcp",
      "headers": { "Authorization": "Bearer ${input:oven-token}" }
    }
  }
}
```

### Other clients

Cursor, Windsurf, Continue, LM Studio and most MCP clients take the same
`mcpServers` entry as Claude Desktop, in their own file (for example
`.cursor/mcp.json`).

### Limits

- **Web assistants** (claude.ai, Gemini web, ChatGPT, Microsoft 365 Copilot)
  only reach servers on the Internet; this server refuses public addresses on
  purpose, so they cannot drive the oven.
- **Self-signed HTTPS** is refused by many clients: on the home network,
  `--http` with the token is simpler; otherwise give a trusted certificate
  (`OVEN_MCP_CERT`, `OVEN_MCP_KEY`).
- Whatever the assistant, heating starts only with `confirm=true` and the
  oven's original thermostat stays in charge.

## Example

> "Preheat the oven to 200 °C with bottom heat, and tell me when the probe
> reaches 65 °C."

The assistant calls `set_elements(bottom=true)`, `start_oven(confirm=true,
setpoint=200)`, then `oven_status` to follow the probe.
