# Design notes

Working notes, not decisions. Everything here is provisional and some of it will
turn out wrong. The measurements these lean on are in
[cli-context.md](cli-context.md).

## Files, not a database

Transcripts, memory and agent definitions as plain files on disk. Readable with
`cat`, versioned with git, and a compaction shows up as a diff. SQLite stays on
the table as a search index later, if plain files stop being enough — not as the
source of truth.

## One directory per agent

```
~/.guild/                       GUILD_HOME, overridable for tests
  CLAUDE.d/                     shared prompt fragments, pulled in by @import
  .claude/skills/               shared skill pool, reached with --add-dir
    format-code/SKILL.md
    review-cpp/SKILL.md
  agents/
    john/                       mounted at /work
      CLAUDE.md                 identity; the CLI assembles it itself
      .claude/
        settings.json           model, permissions
        agents/                 john's own subagents
        skills/                 john's own skills
      memory/
        MEMORY.md               index, always loaded
        prefers-ninja.md        one fact per file
      transcript/
        0000.jsonl              append-only segments
        0001.jsonl
        HEAD                    live segment number + compaction summary
      mailbox/
        inbox/                  queued messages, one file each
        working/                the message of the current turn
        log.jsonl               everything the agent did, append-only
        session                 id of the current session, once /clear changes it
```

The directory *is* the agent's identity, and it is an ordinary Claude Code
project. Measured: switching the working directory switches which `CLAUDE.md` and
which skills the CLI assembles, and two agent directories never see each other's.

No file here is a Guild format. Every one of them is a file the CLI already knows
how to read, which also means the agent can edit its own configuration with the
tools it already has.

There is no central roster file. The list of agents is the list of directories
under `agents/`, so two agents creating a third at the same time cannot corrupt
a shared file.

### Model

The `model` key in the agent's `.claude/settings.json`. That file sits inside the
mounted directory, so the CLI reads it as project settings and Guild passes no
flag at all. `--model` overrides it per invocation if a caller ever needs to, and
`ANTHROPIC_MODEL` overrides both.

### Skills: shared pool, per-agent selection

A skill is a capability, not property of one agent. Three agents needing
`format-code` should not mean three copies that drift apart. So a shared pool at
`~/.guild/.claude/skills/`, plus `agents/<name>/.claude/skills/` for what is
genuinely one agent's own.

The shared pool reaches the CLI through `--add-dir`. Normally that flag grants
file access rather than configuration discovery, but skills and commands are an
explicit exception: Claude Code loads `.claude/skills/` and `.claude/commands/`
from every added directory. So the pool gets mounted read-only next to the agent
and named with `--add-dir`. No symlinks, no copies, no `--plugin-dir`.

Selecting a subset per agent is still open. Skill metadata is re-sent with every
request, so a large pool is not free — but `--add-dir` is all-or-nothing, and
per-skill selection exists only in a subagent's `skills:` frontmatter.

## Transcript in segments

Compaction never rewrites. It closes the live segment, writes a summary into
`HEAD`, and opens the next one. Old segments stay untouched.

This gives three things from one mechanism:

- short-term memory — the live segment
- compaction — the summary in `HEAD`
- conversation history — the old segments, which nobody reads until asked

Starting without history costs nothing: one segment, no compaction, empty `HEAD`.
History arrives later by simply not deleting old segments, with no format change.

## Borrowed formats, borrowed mechanisms

Earlier plan was to invent an `agent.md` carrying both identity and plumbing.
Dropped. The agent directory is a Claude Code project instead, and every format
in it is one the CLI already reads:

- `CLAUDE.md` — the identity. The CLI discovers it under the working directory,
  which is exactly what is wanted once the container guarantees nothing else is
  discoverable. `@path` imports come for free, so `CLAUDE.d` needs no mechanism
  of its own.
- `.claude/settings.json` — model and permissions. JSON, which Qt parses without
  a dependency; the TOML-or-YAML question disappears with it.
- `.claude/skills/<name>/SKILL.md` — `name` and `description` required,
  `allowed-tools` and `disable-model-invocation` optional. Loading is staged:
  metadata always, body on trigger, bundled files only when read.
- `.claude/agents/<name>.md` — the agent's own subagents. `name` and
  `description` required; the body replaces the system prompt rather than
  extending it.

Two levels of delegation then coexist without competing. A subagent is a helper
that dies with the turn that spawned it. A Guild agent outlives the invocation
and owns a transcript and a mailbox. Borrowing the file format does not mean
borrowing the lifetime.

## What a session costs to arrange

Three things the binary insists on, all found by running it rather than by
reading the help:

- `--session-id` **creates**, it does not return. A second turn with the same id
  fails with `Session ID <uuid> is already in use`, so the first process names
  the session and every later one passes `--resume`. Guild tells the two apart by
  the transcript the CLI leaves at
  `<agent home>/.claude/projects/-work/<id>.jsonl` — `/work` with its slashes
  turned into dashes.
- The first id needs no storage. It is a v5 UUID over the agent name, so it is
  derivable and stable. `/clear` moves the process to a new id, which only then
  is saved in `mailbox/session`.
- **An untrusted workspace silences the agent's own settings.** Without
  `projects["/work"].hasTrustDialogAccepted` in the agent's `.claude.json`, the
  CLI prints `Ignoring 6 permissions.allow entries` and carries on with its
  defaults. `up` writes that flag, which is the one piece of Claude Code state
  Guild owns rather than borrows.

## Isolation: flags or a container

The problem: an agent should get its own directory and nothing else. Measurements
say flags cannot deliver that. `--setting-sources 'project'` assembles the
agent's memory and skills but also drags in `~/.claude/CLAUDE.md` and every
`CLAUDE.md` found walking up the tree, including across a git boundary.
`--setting-sources ''` assembles nothing at all. There is no middle setting, and
relocating `HOME` or `CLAUDE_CONFIG_DIR` breaks auth, because credentials live
there too.

A container inverts the problem instead of fighting it. Rather than subtracting
what the CLI adds, arrange for there to be nothing to add:

- empty `HOME` in the container, so no global `CLAUDE.md` exists
- nothing above `/work`, so the upward walk finds nothing
- default `--setting-sources`, letting the CLI assemble `/work/CLAUDE.md` and
  `/work/.claude/skills/` on its own
- `--permission-mode bypassPermissions`, because the container is the sandbox and
  nobody is there to approve anything; the agent's own `deny` rules still apply.
  What stays exposed is what is mounted writable, and the token, which the agent
  can read and the open network could carry away
- mount only the agent's directory and whatever project it works on

The whole flag matrix then becomes unnecessary; `--output-format stream-json` is
the only one left that matters, together with its `--input-format` twin.

Three things to know going in:

1. **The token still crosses the boundary.** A container does not remove the auth
   problem. `claude setup-token` produces a year-long subscription token
   (`sk-ant-oat01-…`), injected as `CLAUDE_CODE_OAUTH_TOKEN` — the one thing that
   must get inside. `docker run --env KEY` with no value takes the value from
   the client's environment, so Guild names the variable and never reads it: the
   secret stays out of argv and out of Guild's code. The cost is that the
   variable is exported in the host shell, where it also takes precedence over
   the keychain and silently changes how every other `claude` authenticates.
   Docker stores the value in the container, so `docker inspect` shows it, and a
   new token needs `down` and `up`.
2. **The network stays open** to the Anthropic API, so this is not network
   isolation.
3. **Container startup costs.** Invoking the binary once per turn adds that cost
   every turn. One long-lived container per agent avoids it — and fits the model
   anyway, since the agent already owns a directory and a lifetime.

Point 3 argues for the container rather than against it: it becomes the natural
boundary of an agent.

## The agent lives without the CLI

The container runs `guild-worker`, which takes messages from the mailbox and
writes them to one long-lived `claude` process, started at the first message. A
turn belongs to the agent, not to the terminal that asked for it: `send` queues a
message and returns, `run` queues one and watches its turn, and Ctrl-C ends only
the watching.

- **The mailbox is files.** A message is written under a name starting with a dot
  and then renamed, so the worker never sees half of one. Names start with a UTC
  timestamp, which makes alphabetical order the queue order.
- **One turn at a time.** A message written mid-turn is absorbed into the
  running turn and gets no result of its own. So the worker holds the next one
  back until a `result` carries the uuid of the message it sent. Other results,
  such as those after background work, are only logged.
- **A dead process is replaced.** If `claude` dies, the turn fails with its error
  and the next message starts a new process with `--resume`.
- **The log is the only channel back.** `log.jsonl` holds the lines `claude`
  prints, between `started` and `finished` events of type `guild`. `run` and
  `logs` read that file and nothing else.
- **Agents write to each other through the same inboxes**, see
  [mailbox.md](mailbox.md).
- **An interrupted turn is reported, not repeated.** It may already have changed
  files or sent something. The messages queued behind it stay queued.
- **`down` stops, `up` recreates.** Everything worth keeping is mounted from the
  host, so a stopped container is replaced, which also picks up a new image and
  token. The restart policy is `unless-stopped`: an agent returns after a crash or
  a reboot, but not after `down`.

### Why one process and not one per turn

Both were measured on Claude Code 2.1.358. The prompt cache does not decide it: a
plain turn reads and writes the same number of tokens either way.

- **Background work.** With `--print` and a single prompt, the process waits for
  background commands to end, which blocks the queue. A live process stays
  available and still reports when they finish.
- **`CLAUDE.md` changes at a clear point.** A live process keeps the version it
  started with until `/compact`, `/clear` or a restart. A process per turn picks
  an edit up at once, which appends the whole file to the conversation each time.
- **Speed.** A short reply takes about 1.4 s instead of 2.1 s.

The price is about 160 MB of memory per idle agent, and a worker that has to
follow a protocol instead of an exit code.

## Nothing left to configure

Once the formats are borrowed and the paths come from `Workspace` and
`AgentDirectory`, the run recipe has no configuration file behind it:

| what `docker run` needs | where it comes from |
|---|---|
| image | `GUILD_IMAGE`, defaulting to `guild-agent:latest` |
| container name | derived, `guild-<agent>` |
| mount at `/work` | `AgentDirectory::path()` |
| shared skills, read-only | `Workspace::sharedSkillsPath()` |
| inboxes of the other agents | `Workspace::agentNames()` |
| `--add-dir` | that same path inside the container |
| working directory | fixed, `/work` |
| `HOME` | fixed, an empty directory |
| `GUILD_HOME`, `GUILD_AGENT` | fixed `/guild`, and the agent's name |
| token | `CLAUDE_CODE_OAUTH_TOKEN`, passed through |
| detach, removal, limits | policy in code |
| model, permissions, skills, subagents | the agent's own `.claude/`, which Guild never reads |

Two environment variables on the host and two classes. A `guild.json` was drafted for the
image and the mounts and then turned out to carry nothing that is not either
derivable or global.

One thing genuinely resists this: **which project an agent works on**. It is the
only per-agent fact with no place to live. Deferred rather than solved — an agent
gets its own directory and nothing else until there is an agent with real work to
do. When that comes, the answer in keeping with everything above is a symlink,
`agents/john/projects/guild`, since that is configuration through the file system
again.

## Open

- Whether Docker will bind-mount onto a path that is a symlink inside the mounted
  directory, which decides whether the project symlink above can work at all.
- Giving an agent a subset of the shared pool rather than all of it, given that
  `--add-dir` is all-or-nothing.
- Whether `@path` imports resolve across a read-only mount and outside the
  project directory. Untested.
- Compaction trigger, memory retrieval, parallelism, failure semantics — see the
  open questions in [idea.md](idea.md).
