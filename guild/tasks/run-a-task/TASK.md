---
description: guild task <name> runs the task and closes it
assignee: john
status: open
priority: high
---

`guild tasks` only lists. Make `guild task <name>` actually run one:

- read the task, take `assignee:` as the agent
- mount the task directory read-write at `/task` in that agent's container
- send the body of `TASK.md` as the prompt
- set `status: in-progress` before the turn, `status: closed` after a
  successful one

Refuse a task with no `assignee:` — that is backlog, not work. Refuse one that
is already closed.

Rewriting one field of the frontmatter must not lose the rest of the file.
