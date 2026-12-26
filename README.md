# guild

A C++ framework for running teams of Claude Code agents.

You talk to one agent, the manager. Behind it stands a team you put together: a researcher, a reviewer, someone who knows the build system. The manager decides who does what, hands out the work, collects the answers and comes back with one reply. You never manage the team, only the manager.

> **Status:** early and unfinished. The lowest layer works and the first parts of the runtime are in place. The manager, routing between agents, compaction, memory and the UI are still at the design stage.

## Why a framework

Calling the `claude` CLI once is a shell script. The interesting part starts after that:

- **Agents outlive a single call.** An agent that forgets everything between turns is just a prompt. It needs a history of its own.
- **Context runs out.** Long-lived agents have to compact themselves automatically, without losing the thread.
- **Memory isn't context.** What an agent knows has to survive compaction, so it lives outside the context window and gets pulled back in when needed.
- **Agents talk to each other directly.** Messages go from one agent to another, wait in a queue and get answered, without going through the user.

## Architecture

Three layers, each a separate target:

- **`claudecpp`** starts the `claude` binary (directly or in Docker), parses its `stream-json` output and turns it into typed events. It knows nothing about agents or teams and could be published as a standalone library.
- **`guildcore`** is the runtime: agents, their histories, compaction, memory, routing between agents and scheduling.
- **app** will be a Qt/QML chat window with the manager and an inspector for the team.

Every agent is a directory on disk and an ordinary Claude Code project, with its own `CLAUDE.md`, settings, skills, memory and history. Everything is plain files, so you can read it with `cat` and version it with git.

## What works now

- `claudecpp`: running commands, parsing `stream-json`, and building `claude` and `docker run` / `docker exec` commands
- `guildcore`: finding the workspace and an agent's directory, and running one agent's turn in a Docker container while keeping its conversation across turns
- `guild-gui`: a Qt/QML chat window with a list of agents, their live conversations and state, starting and stopping them, and sending messages; built when Qt Quick is available
- unit tests for all of them (GoogleTest)

The idea and the design notes are in [`doc/`](doc/).

## Building

Qt 6, GoogleTest, CMake and a C++20 compiler. Running agents needs the `claude` CLI and Docker.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j$(nproc)
ctest --test-dir build
```
