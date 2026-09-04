---
name: idea-md-is-not-binding
description: doc/idea.md is loose thinking; a better answer overrides it and the file gets rewritten.
metadata:
  type: project
---

Nothing in `doc/idea.md` is a specification. The standing rule inside it is to
start from what Claude Code already does, because those formats come from people
who measured what works — but to re-check the assumption behind anything
borrowed, since Claude Code solves a different problem.

**Why:** the design is still moving, and a document treated as binding stops the
design from moving.

**How to apply:** rewrite the file when the answer changes instead of adding a
contradicting section. See [[guild-docs-are-english]].
