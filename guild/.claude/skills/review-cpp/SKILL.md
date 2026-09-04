---
name: review-cpp
description: Review C++ code for correctness, ownership and lifetime bugs. Use when asked to review, audit or check a C++ or Qt change.
allowed-tools: Read, Grep, Glob
---

# Review C++

Read the change first, then the code around it. Report findings, do not edit.

Look for, in this order:

1. **Lifetime.** Dangling references, a `QObject` with no parent, a raw pointer
   stored past the scope that owns it, iterator invalidation.
2. **Ownership.** Who deletes this? If the answer is not one place, say so.
3. **Correctness.** Off-by-one, an early return that skips cleanup, a signal
   connected twice, a `const` method that mutates through a pointer.
4. **Qt specifics.** A `QProcess` used from a thread other than its own, a
   `QString` built in a loop, `QStringLiteral` missing on a hot path.

Report each finding as `file:line` plus one sentence. No praise, no summary of
what the code does. If nothing is wrong, say nothing is wrong.
