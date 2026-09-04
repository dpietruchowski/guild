# The app

Loose thinking, not a decision. Nothing here is binding until something is
built and measured against it.

## What the app is for

A terminal shows one conversation. That is the whole problem. Guild's claim is
that several agents work at once in separate context windows, and a claim that
cannot be seen is indistinguishable from a claim that is false.

So the app has one job: **make a team visible at a glance**. Everything else it
does — reading the backlog, sending a turn, browsing a transcript — a terminal
already does well enough. Being able to watch four agents working at the same
time is the thing that has no terminal equivalent.

That rules out the obvious design. A chat client with a sidebar of contacts is
familiar, and it is wrong here: it shows one conversation at a time, which is
exactly the limitation the app exists to remove. Chat is a mode inside the app,
never its frame.

## The window

Three columns, no modal states, nothing that blocks anything else.

### Left — the roster

One card per agent, narrow. Each card carries:

- name and a colour, derived from the name the way the session UUID is, so it
  is stable without being configured
- the model, as a small badge — the agents differ, and that difference should
  be visible without opening anything
- state: stopped, idle, working
- the task it is on, one line, or nothing
- **a context gauge**: how full its window is, filling as the turn runs

The gauge is the point of the whole screen. Four gauges side by side, moving
independently, is what a single Claude Code session cannot show, because it does
not have four windows. If one element earns its pixels, it is this one.

Selecting an agent filters the right column. Dragging a task onto an agent
assigns it.

### Centre — the board

Task cards in three lanes: open, in progress, closed. Widest column, because it
is where the human steers.

A card shows a priority stripe down its left edge, the `description` line as its
title, and an assignee chip. Dragging a card between lanes rewrites `status:` in
its `TASK.md`. Dragging it onto a roster card rewrites `assignee:`. Creating a
card creates the directory and the file.

Every gesture is a small edit to a file that a person can also make in an
editor, and undo with `git revert`. The board is a view of `tasks/`, never the
place where a task really lives.

### Right — the activity

The live stream of every agent at once, interleaved, each line prefixed with the
agent's colour and name. Tool calls collapse to one line (`→ Bash`), assistant
text appears in full, and a finished turn ends with its token and context line.

Selecting an agent narrows the stream to that agent and adds a prompt box at the
bottom. That is the chat: a mode you enter, not the shape of the window.

### Bottom

A thin bar: how many agents exist, how many are running, tokens spent so far,
and the path of the guild home. The path matters — it says out loud that this
window is looking at a directory.

## Principles

**Everything on screen is a file.** Every card, badge and setting maps to a
path, and a detail panel shows which. The app must never be the only place a
thing exists.

**The disk wins.** Edit a `TASK.md` in vim and the board updates. The app
watches the workspace; it does not own it. Two sources of truth would drift, and
the file is the one that survives the app being closed.

**Nothing is modal.** An agent working never blocks reading another agent, the
backlog, or a transcript.

**No bare spinners.** An agent that is busy shows what it is doing: the last
tool, elapsed time, tokens arriving. A spinner would hide the one thing worth
watching.

## An agent's own page

Behind a roster card, a drawer: identity (`CLAUDE.md`), memory files, its own
skills and subagents, and past turns. Mostly read-only, with a way to open the
real file in an editor. This is where "John is a colleague with a history"
becomes something you can look at rather than something in a README.

## What it is not

- Not an editor. It opens files in the user's editor and does not try to be one.
- Not a scheduler. Guild starts agents and gives them turns; deciding what to do
  next is the agents' job, through the task skills.
- Not a place where state lives. Close it and nothing is lost.
