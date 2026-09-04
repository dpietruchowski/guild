---
name: write-commit
description: Write a Conventional Commits message for a staged change. Use when asked for a commit message or to commit work.
allowed-tools: Bash, Read
---

# Write a commit message

Read `git diff --staged` first. A message describing something that is not in
the diff is worse than no message.

Subject: `type(scope): imperative summary`, lowercase, no trailing period, under
72 characters. Types: `feat`, `fix`, `refactor`, `test`, `docs`, `build`,
`chore`.

Body only when the subject is not enough. One paragraph, 3–5 lines wrapped at
72 characters, and it answers *why*, never *what* — the diff already says what.

Never add attribution or co-author trailers.
