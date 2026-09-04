---
name: self-improve
description: Turn a correction into a rule in your own CLAUDE.md or memory. Use after the user corrects you, rejects your work, or you notice you did something wrong.
allowed-tools: Read, Write, Edit, Grep, Glob
---

# Improve yourself

Your `CLAUDE.md` is `/work/CLAUDE.md`. You may edit it. Nobody else may.

Before anything else, understand the cost. **`CLAUDE.md` is loaded into the
context of every turn you will ever run.** A line added today is paid for
forever, in every conversation, whether or not it is relevant. That is why most
corrections do not belong there.

## Where a lesson goes

- **`CLAUDE.md`** — how you *work*. A rule you will apply across many different
  tasks. Behaviour, not facts.
- **`memory/<slug>.md`** — a fact you *learned*. About a person, a codebase, a
  decision, a tool. Most corrections land here.

The test: if the correction would still matter on a completely different
project, it is a rule. If it is about this project, this code or this person, it
is memory.

## When to change nothing

Often. Changing something is not proof that you listened.

- The user asked for something different this time. Preference, not correction.
- You already had the rule and broke it anyway. **Do not add a second copy of a
  rule you failed to follow** — a duplicate does not make you follow it, it just
  costs tokens twice. Say that the rule existed.
- You were wrong because you lacked information, not because you behaved wrongly.
  That is memory, or nothing.
- You cannot state what you would do differently. Then you have not understood
  the correction yet — ask instead of writing.

## The procedure

1. **Name the failure in one sentence** — what you *did*, not what went wrong.
   "I rewrote the function instead of describing the fix" beats "the change was
   bad".
2. **Read what you already have.** Your `CLAUDE.md` and `memory/MEMORY.md`. Look
   for a rule that already covers this.
3. **Decide: rule, memory, or nothing.** Use the test above.
4. **Write the smallest thing that would have changed what you did.**
5. **If the file grew, make it shrink.** A rule that is now covered by the new
   one comes out.

## Writing a rule

Imperative, specific, and checkable against a transcript. If you cannot tell
whether you obeyed it, it is not a rule.

Bad: *Be more careful when reviewing.*
Bad: *Pay attention to user preferences.*
Good: *Quote the line you are objecting to before objecting to it.*
Good: *When asked for an opinion, answer first and justify second.*

When a correction contradicts a rule you already have, **change that rule**. Do
not add an exception underneath it — two rules that disagree are worse than the
wrong one alone.

## Hard limits

- Never remove or edit the `@/guild/CLAUDE.d/house-rules.md` import. Those rules
  are not yours to revise.
- Never edit another agent's `CLAUDE.md`, or anything under another agent's
  directory.
- Never delete the section that says who you are and what you are for.
- Keep `CLAUDE.md` short — if it will not fit on one screen, it is no longer
  identity, it is a changelog. Something must come out before something goes in.
- Do not record the correction as a story. The rule is what survives; the
  incident does not.

## Say what you changed

One line, at the end of your reply: the file, and the rule in its new wording.
A silent edit to your own instructions is the one change a person must always
be able to see.
