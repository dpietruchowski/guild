---
name: guild-forbids-comments
description: The Guild repository allows no comments at all in .cpp, .h and .qml files.
metadata:
  type: project
---

Every comment form is banned in `.cpp`, `.h` and `.qml`: `//`, `/* */`, header
blocks, `TODO`, section separators. There is no "why not what" exception.

**Why:** reasons go into the commit message or `doc/`, where they are read on
purpose rather than skimmed past.

**How to apply:** flag any comment in a reviewed diff as a violation, and note
that existing comments in the repository are not a style precedent.
