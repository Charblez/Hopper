# ADR: Players tab

- **Date:** 2026-12-21
- **Status:** Proposed
- **Scope:** new `src/players/`, the server dashboard, console line parsing

## Context

The old Hopper had a players tab backed by a SQL table keyed on the server's database id. Hopper now keeps servers in folders, and `Server.id` changes on every launch, so that storage can't be carried over. The old version also reset every role when a file couldn't be read, sent commands without checking them, and could only make changes while the server ran.

## Decision

- **Minecraft's files are the source of truth** for ops, whitelist and bans. `PlayerListFile` reads and edits them, keeping entries and keys it doesn't know. A file that can't be parsed keeps its last known contents on screen and is never written to.
- **Running server:** changes go through the console. `PlayerManager` reports success only when the files or the online list show it, and says so after five seconds if they don't.
- **Stopped server:** changes are written to the files. While a server starts or stops nothing can be changed. Adding someone who never joined needs a running server, because only the server can look up their id.
- **History:** `PlayerActivity` belongs to each `Server` and records sessions even when the tab is closed. `PlayerHistory` saves first seen, last seen and playtime to `hopper_players.json` in the server's folder, up to 5000 players. Modpacks can't replace that file. Dates before Hopper kept a history come from the world's player files.
- **Chat** is kept in memory only, 25 lines per player, until the next start.
- **Console lines** are parsed in one place, `PlayerLogLine`, which matches whole messages. Chat that quotes "Alex left the game" no longer changes the online list. Bedrock names with a Floodgate prefix are recognised.
- **Skins** come from crafthead.net, one 64×64 image per player, only for rows on screen and only for Mojang accounts. They are cached for a week. Replies over 256 KB or of any other size or format are dropped.

## Consequences & Risks

- Player ids of listed Mojang accounts are sent to crafthead.net. Without a connection, initials are shown.
- Playtime counts only while Hopper runs the server; time played before this version or while the server is detached is missing.
- Ban plugins that keep their own list aren't shown, and a ban through them is reported as not confirmed.
- Name and reason are cleaned before they reach the console: names must match Minecraft's characters and reasons are one line of at most 200.

## Verification

`PlayerDataTests` covers parsing, files, history, merging, filters, edits on a stopped server and skin limits. `PlayerCommandTests` runs commands against a stand-in server process. `PlayersTabTests` covers the page. A real Minecraft server, Bedrock players and live skins need a hand test.
