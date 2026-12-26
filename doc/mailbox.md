# Mail between agents and the user

A proposal, nothing here is built yet. Today a message goes one way, from the
user to an agent, and is bare text. The answer ends up in the agent's log. This
note makes mail two-way, so that agents can write to the user and to each other,
and so that a chat window has something to show.

## The message

A file with frontmatter, the same shape as `TASK.md`:

```
---
from: john
to: user
thread: 20261226T190312481-3fa91c02
---
The build is fixed. Two tests are still red, details in the task.
```

- The file name is the message id, as it is now.
- `thread` is the id of the first message in the conversation. A message without
  it starts a new thread.
- `user` is a reserved name for the human. No agent can be called that.
- `automatic: true` marks a reply the worker sent, see below.

In code this is `Envelope`, the name [idea.md](idea.md) already uses.

## Where it lives

```
guild/mail/
  user/  inbox/  done/
  john/  inbox/  working/  done/
  kate/  inbox/  working/  done/
```

`guild/mail` is mounted writable into every container at `/guild/mail`. Sending
is a rename into the recipient's `inbox`. No daemon routes anything, and a new
agent is reachable without restarting the others.

- A handled message moves to `done` instead of being deleted. That is the
  conversation history.
- `log.jsonl` and `session` stay in `agents/<name>/mailbox`. The log shows what an
  agent is doing. The mail shows what it wanted to say.

The cost: any agent can read another's mail or forge a sender. Tasks are already
shared on the same terms.

## How an agent sends

A small command in the image, `guild-mail`, described to agents by a shared skill:

```
guild-mail send kate "Please review the change in ..."
guild-mail send user --thread 20261226T190312481-3fa91c02 "Which branch?"
```

It fills in `from`, the id and the thread, and does the rename. An MCP server
would do the same but would add its tool description to every request.

There is no `--wait`. An agent waiting inside a turn blocks its own queue, and two
agents waiting for each other would never finish. The answer arrives as a new
message and starts a new turn.

## Who gets the answer

**The final text of a turn is sent to whoever wrote the message, unless that
message was itself automatic.** The same rule holds for the user and for agents.

1. The user asks john for something. John's final text comes back to the user.
2. John asks kate during that turn. Kate's final text comes back to john, marked
   `automatic`.
3. That wakes john. His final text now goes to nobody, so two agents cannot thank
   each other forever. To tell the user the result, john sends it.

Step 3 is the weak spot: an agent can forget. So the worker puts a header on every
message, which names the sender and the thread and says whether the final text
will be delivered.

A failed or interrupted turn is answered too, with the error. The sender is never
left waiting for a turn that is already over.

## Slash commands

`/clear` and `/compact` work only when they start the text, so the header would
break them. They get their own command, `guild command john /compact`, which
passes the text through unchanged. As a side effect, mail from another agent
cannot clear someone's context.

## What changes for the user

- `guild send` and `guild run` work as before.
- `guild inbox` lists what agents wrote and marks it as read.
- `guild command` is new.

## Left out for now

- A limit on how long two agents may keep writing to each other on purpose.
  `guild down` stops them.
- Group messages and channels.
- Attachments. Agents have no shared directory to point at until projects are
  mounted.
