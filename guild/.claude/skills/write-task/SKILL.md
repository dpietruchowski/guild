---
name: write-task
description: File a task into the guild backlog. Use when asked to create a task, write one up, split work into tasks, or put something in the backlog.
allowed-tools: Read, Write, Grep, Glob, Bash
---

# File a task

A task is a directory under `/guild/tasks/<slug>/` holding `TASK.md`. The body
of that file becomes the **entire prompt** of a fresh turn for another agent, in
a container that has none of this conversation. Write it for someone who was not
here.

Check what is already filed before adding to it — see [[find-task]].

## Research before writing

Do not turn a one-line request into a one-line task. Before writing anything:

1. **Read the code the task touches.** Find the files, the class, the test that
   covers it. A task that names `StreamJsonParser::feed` is actionable; a task
   that says "fix the parser" is a second research job for whoever picks it up.
2. **Check it is not already done, or already filed.** `ls /guild/tasks`, grep
   the frontmatter as [[find-task]] describes, and look at recent commits.
3. **Find out how it is done here.** The repo's own conventions beat your
   defaults — read a neighbouring file rather than assuming.

## Ask when you do not know

If after that research something is still genuinely unclear, **ask the user and
wait**. Do not guess and do not write the task with the guess buried in it.

Ask when the answer changes what gets built:

- the goal is ambiguous and two readings lead to different code
- you cannot tell what "done" means
- it needs a decision that is the user's, not yours — a format, a name that
  will be public, a tradeoff between two designs
- you found a conflict between the request and what the code already does

Do not ask about things you can find out yourself by reading the repo. One
round of questions, specific, not a questionnaire.

## Then write it

```markdown
---
description: one line, what will be true when this is done
assignee: sambor
status: open
priority: high
---

The prompt for the agent that picks this up.
```

- `description` — one line, present tense, the finished state. It is what shows
  in `guild tasks`.
- `assignee` — an agent name, or leave it empty for backlog. Only assign
  someone if you know it is their job.
- `status` — `open`, `in-progress` or `closed`. Absent means `open`. A task you
  are filing is `open`; you never file one in another state.
- `priority` — `highest`, `high`, `medium`, `low`, `lowest`. Absent means
  `medium`. Reserve `highest` for something that blocks other work.
- Slug — kebab-case, names the outcome (`stop-containers`), not the activity
  (`fix-container-stuff`).

The body says what to do and how to know it worked. State the constraints that
are not obvious from the code, name the files, and say what is out of scope.
If there is a decision you resolved with the user, write the decision down —
the agent picking this up will not have that conversation.

Never close a task you are filing, and never edit someone else's task to close
it. `status` is moved by whoever does the work, or by Guild when a turn on that
task succeeds.
