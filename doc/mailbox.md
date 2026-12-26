# Messages between agents

The user and the agents write to an agent the same way, with `guild send`. The
message lands in the recipient's inbox, and the worker feeds it to `claude` as
the next turn. The agent never reads the inbox itself.

## The message

What the user writes arrives unchanged. What an agent writes gets a header:

```
[from: kate]

The review is done. Two remarks, both in worker.cpp.
```

- `guild send` adds the header, taking the name from `GUILD_AGENT`, which is set
  in every container. The agent does not type it.
- A message without a header is from the user. That keeps `/compact`, `/clear` and
  skills working, since they must start the text. It also means a command sent by
  an agent is plain text, so no agent can clear another's context with it.
- Further fields can go on the same line later: `[from: kate, task: fix-login]`.
- The `started` event in `log.jsonl` repeats the sender in `from`, `user` included.

The header is a convention, not a proof. An agent can write a file into an inbox
by hand and sign it as anyone. Agents of one guild trust each other.

## What an agent is told

[docker/team.md](../docker/team.md) explains the header, `guild list` and
`guild send`. The image holds it as `/etc/claude-code/CLAUDE.md`, which Claude
Code loads for every session, so no agent's `CLAUDE.md` has to import it.

It is not passed with `--append-system-prompt`, because a resumed session keeps
the system prompt it started with until `/compact`. An agent with a history never
saw the text, looked for its teammates with the built-in `ListAgents`, which sees
nobody in a container, and reported that they were not running. Memory files are
read again on every start.

## How it reaches the others

The image contains `guild`. In the container `GUILD_HOME` is `/guild`, and the
inbox of every other agent is mounted there:

```
agents/kate/mailbox/inbox  ->  /guild/agents/kate/mailbox/inbox
```

Only the inbox is mounted, so an agent cannot reach a teammate's memory, home or
log. It can read messages that are still waiting there.

Mounts are fixed when the container is created. A new agent can write to
everyone, but the others see it only after their own `down` and `up`.

## Why there is no waiting for an answer

An answer is another message. An agent that asks something ends its turn and is
woken when the answer arrives.

The alternative was `guild run`, which waits and prints the recipient's final
text. In trials with three agents it lost answers: john asked kate, kate had to
ask bob, and her turn ended with "I asked bob", which is what john received.
Restarting john while he waited lost the answer too. With `send`, both cases
worked, because the message stays in the inbox until it is handled.

The cost is that a teammate has to remember to send the result. The instruction
says so, and asks for no messages that only confirm or thank, so that two agents
do not keep waking each other.

## Limits

- An agent is not told that the recipient is stopped. Docker is not reachable from
  the container, so `guild send` cannot check. The message waits.
- For the same reason `up`, `down` and `run` do not work in a container.
- Nothing stops two agents from writing to each other forever, except
  `guild down`.
- An agent cannot write to the user. Its replies are in `guild logs`.
