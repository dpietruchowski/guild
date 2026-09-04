---
description: guild task <name> runs the task and moves it to done
assignee: john
priority: high
---

`guild tasks` only lists. Make `guild task <name>` actually run one:

- read the task, take `assignee:` as the agent
- mount the task directory read-write at `/task` in that agent's container
- send the body of `TASK.md` as the prompt
- on a successful turn, `mv` the directory from `tasks/open/` to `tasks/done/`

The move is a rename on purpose: it is atomic, so two agents can never take
the same task once turns run in parallel.

Refuse a task with no `assignee:` — that is backlog, not work.
