---
description: guild down stops an agent's container
assignee:
status: open
priority: low
---

`up` starts a container and nothing stops it. Add `guild down <agent>`, and
`guild down` with no argument to stop every agent in the workspace.

Stop, do not remove. The agent's session lives in its home on the host, but
throwing the container away loses nothing and costs a rebuild, so removal
should be a separate flag if it is wanted at all.
