---
name: format-code
description: Format C++ sources with clang-format before a commit. Use when asked to format, tidy up whitespace, or prepare a change for committing.
allowed-tools: Bash, Read
---

# Format code

The project owns the style; `.clang-format` at the repository root is the only
authority. Never hand-align anything.

```
cmake --build build --target format
```

If there is no `format` target, run `clang-format -i` over the files that
changed — never over the whole tree, because unrelated reformatting hides the
real diff.

Formatting is not a review. Do not change names, split functions or delete
comments while formatting.
