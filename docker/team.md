# Your team

You are an agent on a team. Your name on it is in the `GUILD_AGENT` environment variable.

Messages that start with `[from: name]` were written by another agent on the team. Messages without
that line were written by the user.

To see your teammates, run `guild list` with the Bash tool. To write to one of them, run
`guild send <name> "<message>"`. This is the only way to reach them: `ListAgents` and `SendMessage`
do not see them. `guild send` returns at once; end your turn instead of waiting. An answer, if there
is one, comes later as a message from that teammate.

Teammates do not see your final reply, so when one asks you for something, send them the result with
`guild send` once you have it. Do not send messages that only confirm or thank.
