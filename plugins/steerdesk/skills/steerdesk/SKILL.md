---
name: steerdesk
description: Orient on SteerDesk (kunkundi/steerdesk), a cross-platform remote desktop with DeskHub, terminal CLI, and MCP. Use when the user asks what SteerDesk is, how to connect by device ID or LAN IP, which client or doc to open, or how to contribute without inventing commands.
---

# SteerDesk

SteerDesk is a lightweight remote desktop for Windows, macOS, and Linux hosts, controlled from desktop, web, mobile, and terminal clients. It is built on MiniRTC and supports self-hosting. Website: https://steerdesk.hrids.com/ · Source: https://github.com/kunkundi/steerdesk · License: GPL-3.0-only.

## Pick the right surface

| Goal | Start here |
| --- | --- |
| Install a GUI client | [README downloads](https://github.com/kunkundi/steerdesk/blob/dev/README.md#download) or https://steerdesk.hrids.com/ |
| Connect by 9-digit device ID | [Quick start](https://github.com/kunkundi/steerdesk/blob/dev/README.md#quick-start) |
| Connect by LAN IP / hostname | [Direct IP](https://github.com/kunkundi/steerdesk/blob/dev/README.md#lan-direct) (default port `52888`, six-character password) |
| Terminal control | skill `steerdesk-cli` · [CLI section](https://github.com/kunkundi/steerdesk/blob/dev/README.md#cli) · [apps/cli/README.md](https://github.com/kunkundi/steerdesk/blob/dev/apps/cli/README.md) |
| Let an agent operate a remote PC | skill `steerdesk-mcp` · [MCP section](https://github.com/kunkundi/steerdesk/blob/dev/README.md#mcp) · [apps/mcp/README.md](https://github.com/kunkundi/steerdesk/blob/dev/apps/mcp/README.md) |
| Build from source | skill `steerdesk-build` · [docs/BUILD_EN.md](https://github.com/kunkundi/steerdesk/blob/dev/docs/BUILD_EN.md) |
| Self-host signaling / TURN | [docs/SELF_HOSTING_EN.md](https://github.com/kunkundi/steerdesk/blob/dev/docs/SELF_HOSTING_EN.md) · https://github.com/kunkundi/steerdesk-server |
| Linux headless host console | [docs/HEADLESS_EN.md](https://github.com/kunkundi/steerdesk/blob/dev/docs/HEADLESS_EN.md) · [docs/COMMAND_LINE.md](https://github.com/kunkundi/steerdesk/blob/dev/docs/COMMAND_LINE.md) |
| Trusted-device restriction | [Trusted devices](https://github.com/kunkundi/steerdesk/blob/dev/README.md#trusted-devices) · [docs/CONNECTIONS.md](https://github.com/kunkundi/steerdesk/blob/dev/docs/CONNECTIONS.md) |

## Hard rules for agents

1. Prefer project docs over memory. Do not invent CLI flags, MCP tool names, ports, or settings keys.
2. Device IDs are **9 digits**. Connection passwords are entered in the UI, a hidden terminal prompt, or the MCP panel — never ask the user to paste passwords into chat, commits, or agent tool args.
3. Current CLI and MCP connect by device ID only. They do **not** support IP direct, and they cannot join a host that enables “only trusted devices”.
4. Public signaling defaults used by the CLI docs: `steerdesk.hrids.com` port `9099`. Self-hosted clients must use the same server on both ends.
5. When unsure, open [docs/README.md](https://github.com/kunkundi/steerdesk/blob/dev/docs/README.md) (doc index) or the English user guide [docs/USER_GUIDE_EN.md](https://github.com/kunkundi/steerdesk/blob/dev/docs/USER_GUIDE_EN.md).

## Repo map

- `apps/desktop` — Slint desktop controller/host (Xmake target `steerdesk`)
- `apps/cli` — terminal controller (`steerdesk-cli`)
- `apps/mcp` — local MCP server and panels (`@chunkdash/steerdesk-mcp`)
- `apps/android`, `apps/ios`, `apps/harmony` — mobile / HarmonyOS controllers
- `docs/` — user, build, self-hosting, architecture
- `localization/` — UI strings

## Feedback

Ask the user before filing GitHub issues. Desktop diagnostics: **Main menu → Feedback & suggestions → Export diagnostic logs**. Include OS versions, client versions, connection mode, and steps; scrub private data first.
