---
name: design-note
description: Write or update a note in doc/ recording a design decision and its reason. Use when a decision has just been made and needs to survive the conversation.
allowed-tools: Read, Write, Edit, Grep, Glob
---

# Design note

A note has four parts, in this order, and no others:

1. **The problem**, stated so someone who was not there recognises it.
2. **What was measured**, with the numbers or the command that produced them.
   No measurement, no claim.
3. **The decision**, one paragraph, present tense.
4. **What was rejected and why.** This is the part that is worth reading in a
   year, so it is never the part that gets cut.

Update the existing note when one already covers the subject; a second note on
the same decision means the two will disagree eventually.

Mark anything provisional as provisional, in the note itself, not in a commit
message nobody will read again.
