---
name: find-task
description: Search the guild backlog for tasks by status, assignee or priority. Use when asked what is open, what is unassigned, what someone is working on, or what to pick up next.
allowed-tools: Bash, Read, Grep, Glob
---

# Find a task

Every task is `/guild/tasks/<name>/TASK.md`. There are no status directories —
`status:`, `assignee:` and `priority:` are fields in the frontmatter, so
searching means grepping the fields, not listing directories.

Field values: `status` is `open`, `in-progress` or `closed`; `priority` is
`highest`, `high`, `medium`, `low` or `lowest`. **An absent field means the
default** — `status: open` and `priority: medium` — so a task with no `status:`
line is open, and a search for open tasks that only greps for `status: open`
will miss it.

## The searches

Everything below runs from anywhere; `rg` is installed in the image.

Every task, name only:

```bash
ls /guild/tasks
```

Open ones — matching the field, plus the files that never set it:

```bash
rg -l '^status: open' /guild/tasks
rg -L -l '^status:' /guild/tasks
```

In progress, or closed:

```bash
rg -l '^status: in-progress' /guild/tasks
rg -l '^status: closed' /guild/tasks
```

Unassigned — an empty `assignee:`, or no such line at all:

```bash
rg -l '^assignee:\s*$' /guild/tasks
rg -L -l '^assignee:' /guild/tasks
```

Assigned to someone:

```bash
rg -l '^assignee: sambor' /guild/tasks
```

By priority:

```bash
rg -l '^priority: (high|highest)' /guild/tasks
```

Full text, when the field is not what you are looking for:

```bash
rg -i 'container' /guild/tasks
```

## Reading the result

`rg -l` gives paths; read the `TASK.md` itself before reporting on a task. The
`description:` line is the summary — quote that, not the body, unless the body
is what was asked for.

When asked what to pick up next: open, unassigned or assigned to you, highest
priority first. Say how many matched, not just the one you chose.

Report that nothing matched when nothing matched. Do not widen the search and
present the result as if it answered the original question.
