---
name: qt-signals
description: Trace a Qt signal to its slots and check the connection for lifetime and threading bugs. Use when reviewing code with connect(), emit, or QObject ownership.
allowed-tools: Read, Grep, Glob
---

# Qt signals

Given a signal, find every `connect` that names it, then answer three questions
for each connection.

1. **Who outlives whom?** A connection dies with either end. If the receiver is
   not a child of the sender and not otherwise owned, the connection is a
   dangling risk — look for a `QObject` context argument in the lambda overload.
2. **Which thread?** A queued connection needs the receiver to have an event
   loop. A direct connection across threads is a data race, whatever the code
   looks like.
3. **How many times?** A `connect` in a function that runs more than once
   connects more than once, and the slot then runs more than once.

Report only the connections that fail one of the three.
