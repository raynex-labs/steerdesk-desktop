---
name: steerdesk-mcp
description: Install and operate SteerDesk MCP so an agent can view and control a remote computer after the user authorizes a device in the local panel. Use for Codex, Claude Code, or DSH remote desktop tasks, MCP tool choice, and panel troubleshooting.
---

# SteerDesk MCP

Local MCP service (`@chunkdash/steerdesk-mcp`) that lets an agent observe and operate a remote SteerDesk host after the **user** picks a device and grants view or control in a local panel. Docs: [apps/mcp/README.md](https://github.com/kunkundi/steerdesk/blob/dev/apps/mcp/README.md), [apps/mcp/DEVELOPMENT.md](https://github.com/kunkundi/steerdesk/blob/dev/apps/mcp/DEVELOPMENT.md). Client releases synchronize the MCP, CLI and DSH versions. Check the source version with `python3 scripts/version.py show mcp` from the repository root.

## Prerequisites

- **This machine:** Codex desktop/CLI, Claude Code, or DeepSeek Harness (DSH) desktop, plus a SteerDesk MCP platform package for the local OS/CPU.
- **Remote machine:** SteerDesk running, online, with a 9-digit device ID and access password. Grant screen recording / accessibility as required by the host OS.
- Node.js **22+** for Codex and Claude Code (DSH plugin packages bundle what they need).
- Signaling must allow temporary `cli` identities. Trusted-device-only hosts are **not** supported by current MCP.

Never request or pass SteerDesk passwords (or OS unlock passwords) in chat or tool arguments. Credentials stay in the panel / OS keychain.

## Install packages

1. Open a successful [build-cli workflow](https://github.com/kunkundi/steerdesk/actions/workflows/build-cli.yml) run (GitHub login required for artifacts).
2. Download the artifact for this machine, for example `steerdesk-mcp-darwin-arm64`, `steerdesk-mcp-darwin-x64`, `steerdesk-mcp-linux-x64`, `steerdesk-mcp-linux-arm64`, or `steerdesk-mcp-win32-x64`.
3. Unzip and keep the inner `.tgz` (example name `chunkdash-steerdesk-mcp-0.2.0.tgz`).

### DeepSeek Harness

```sh
dsh plugin --profile desktop add "/absolute/path/chunkdash-steerdesk-mcp-0.2.0.tgz"
```

Restart DSH, confirm `@chunkdash/steerdesk-mcp` is enabled, then ask to open SteerDesk.

### Codex and Claude Code

Install the downloaded package in a permanent directory and verify the Node entry point. For example, on macOS or Linux:

```sh
mkdir -p "$HOME/steerdesk-mcp" && cd "$HOME/steerdesk-mcp"
npm init -y
npm install "/absolute/path/chunkdash-steerdesk-mcp-0.2.0.tgz"
node node_modules/@chunkdash/steerdesk-mcp/dist/main.js --help
```

Register the server once in the client you use. Substitute the absolute paths to Node and the installed entry point. Find Node with `node -p "process.execPath"` on any platform.

```sh
# Codex desktop
codex mcp add steerdesk -- "/absolute/path/node" "/absolute/path/steerdesk-mcp/node_modules/@chunkdash/steerdesk-mcp/dist/main.js" serve --stdio --panel=browser --browser-launch=host

# Claude Code
claude mcp add --scope user steerdesk -- "/absolute/path/node" "/absolute/path/steerdesk-mcp/node_modules/@chunkdash/steerdesk-mcp/dist/main.js" serve --stdio
```

For Codex CLI with a graphical session, change `--browser-launch=host` to `--browser-launch=system`. For a headless terminal, replace both desktop panel flags with `--panel=terminal`. Claude Code uses automatic panel selection. Restart the client after registration.

## User authorization flow

1. Call `steerdesk_open` and keep the returned `view_id`. For a saved device with prior authorization, use `steerdesk_connect` with its alias and the requested mode.
2. Open any returned `browser_launch_url` immediately, including for an already connected device. In Codex desktop, pass it to `open_in_codex` with `target.type=browser`, `target.url=browser_launch_url`, and `placement=right`. The DSH integration opens it automatically. Treat the launcher as a credential and keep its contents private. If the host cannot open it, show the returned `pairing_command`. For `terminal_command`, ask the user to run it in a separate local terminal. With a local npm installation, invoke those commands with the same absolute Node and entry-point paths used for registration, followed by the returned arguments.
3. For a new authorization, the user chooses the device and grants view or control access in the panel. While they do so, call `steerdesk_get_session` with the `view_id` and `wait_ms=25000`. Repeat on `wait_timed_out` and use the returned `session_id` once ready.

Optional panel choices: save device, remember password, allow future automatic connections (latter two require save device).

## Model tools (agent-facing)

Documented in [apps/mcp/DEVELOPMENT.md](https://github.com/kunkundi/steerdesk/blob/dev/apps/mcp/DEVELOPMENT.md). Core loop:

| Tool | Role |
| --- | --- |
| `steerdesk_open` | Open panel; returns `view_id` |
| `steerdesk_list_devices` | Local device book / auth summary |
| `steerdesk_connect` | Connect by **saved authorized alias** only |
| `steerdesk_get_session` | Status / wait (`session_id` **or** `view_id`) |
| `steerdesk_list_sessions` | Up to 8 concurrent sessions |
| `steerdesk_screenshot` / `steerdesk_wait` | Observe |
| `steerdesk_action` | Mouse/keyboard (`move`, `click`, `type_text`, `hotkey`, `sequence`, …) |
| `steerdesk_desktop` / `steerdesk_desktop_action` / `steerdesk_wait_ui` | Structured UI when the host supports it |
| `steerdesk_files_*` / `steerdesk_clipboard_*` | Files and text clipboard when authorized |
| `steerdesk_unlock` | Lock-screen unlock via saved system password or panel |
| `steerdesk_disconnect` | Tear down |

Destructive-leaning tools include `steerdesk_action`, `steerdesk_unlock`, `steerdesk_clipboard_set`, `steerdesk_files_transfer`, `steerdesk_files_cancel`, `steerdesk_system_command`, and `steerdesk_drag_across`. Prefer screenshots after actions; reuse `operation_id` only to query an in-flight request, never to blindly retry uncertain input.

## Source builds

From repo root (see [apps/mcp/DEVELOPMENT.md](https://github.com/kunkundi/steerdesk/blob/dev/apps/mcp/DEVELOPMENT.md)):

```sh
sh apps/cli/scripts/prepare-deps.sh
xmake f -y --STEERDESK_BUILD_DESKTOP=n --STEERDESK_BUILD_CLI=y --USE_CUDA=n -m release
xmake build steerdesk-cli
cd apps/mcp && npm ci && npm run build
```

From `apps/mcp`, run `node dist/main.js serve --stdio --native-binary "/absolute/path/to/steerdesk-cli"`. Use the same entry point and arguments when registering a source build with your client.
