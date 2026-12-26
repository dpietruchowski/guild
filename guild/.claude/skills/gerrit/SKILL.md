---
name: gerrit
description: Work with code review in the local Gerrit - push a change or a new patch set, read, write, answer and resolve comments, vote Code-Review, merge. Use when asked to review a change, to send one for review, to handle review comments or to merge.
allowed-tools: Bash, Read, Write
---

# Gerrit

The server is `http://172.17.0.1:8080`. Your password is in `~/.netrc`; `curl -n` and `git` read it
themselves. Never print that file. Log in only as yourself.

`<n>` below is the change number, the last part of the change's URL. Every REST answer starts with
the line `)]}'`; `tail -n +2` drops it before `jq`.

## The rules the server enforces

- A change merges after `Code-Review +1` from somebody other than its uploader, with no `-1` or `-2`.
- An unresolved comment blocks the merge.
- A new patch set with code changes drops the votes. Ask for review again.

## Send a change

One commit is one change. In the clone, on a branch off `origin/main`:

```bash
git push origin HEAD:refs/for/main
```

The output has the URL of the change. The commit needs a `Change-Id` line, which the `commit-msg`
hook adds. When the push complains that it is missing, install the hook and amend the commit:

```bash
curl -s -o .git/hooks/commit-msg http://172.17.0.1:8080/tools/hooks/commit-msg
chmod +x .git/hooks/commit-msg
git commit --amend --no-edit
```

To correct a change, amend the same commit, keep its `Change-Id` line and push the same way. A second
commit would open a second change.

## Read a change

State, votes and what still blocks the merge:

```bash
curl -sn 'http://172.17.0.1:8080/a/changes/<n>/detail?o=SUBMIT_REQUIREMENTS&o=CURRENT_REVISION' | tail -n +2 |
  jq '{subject, status, owner: .owner.name, patchset: .current_revision_number, revision: .current_revision,
       votes: [.labels["Code-Review"].all[]? | {name, value}],
       requirements: [.submit_requirements[]? | {name, status}]}'
```

The code, in the clone:

```bash
git fetch origin refs/changes/<last two digits of n, zero-padded>/<n>/<patch set>
git show FETCH_HEAD
```

`git checkout --detach FETCH_HEAD` when you need the files around the diff.

Comments:

```bash
curl -sn http://172.17.0.1:8080/a/changes/<n>/comments | tail -n +2 |
  jq 'to_entries[] | .key as $file | .value[] |
      {id, in_reply_to, file: $file, line, author: .author.name, patch_set, unresolved, message}'
```

The last comment of a thread says whether the thread is unresolved.

## Comment, answer, vote

One call does all of it. Write the body to a file with the Write tool:

```json
{
  "message": "One sentence about the whole change.",
  "labels": {"Code-Review": -1},
  "comments": {
    "libs/cpp/guildcore/agent/agent.cpp": [
      {"line": 42, "message": "What is wrong and why.", "unresolved": true},
      {"line": 57, "in_reply_to": "<id of the last comment in the thread>", "message": "Done.", "unresolved": false}
    ]
  }
}
```

```bash
curl -sn --fail-with-body -H 'Content-Type: application/json' -d @review.json \
  http://172.17.0.1:8080/a/changes/<n>/revisions/current/review
```

Leave out the keys you do not need. An answer goes under the same file and line as the comment it
answers. `unresolved: false` closes the thread, `true` keeps it open.

## Merge

```bash
curl -sn --fail-with-body -X POST -H 'Content-Type: application/json' -d '{}' \
  http://172.17.0.1:8080/a/changes/<n>/submit
```

`409` names the requirement that is not met. Meet it; do not look for a way around it. When the
reason is a conflict with `main`, run `git fetch origin`, `git rebase origin/main` and push again.

## Tell the other side

Gerrit does not notify anybody. After you send a change, a review or an answer, write to the
teammate with `guild send`: the URL and what you need from them. The remarks themselves stay in
Gerrit, do not repeat them in the message.
