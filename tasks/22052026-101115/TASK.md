# Be able to change task status

## Metadata
STATUS: BLOCKED
PRIORITY: 50
TAGS: [feature, ux]
REQUIRES: 27052026-132220

## Description
Blocked by [Actually decide on valid STATUS values and validate them](../27052026-132220/TASK.md)

Currently to mark a task as CLOSED one must do so manually which more than anything is annoying when it's a task you did alongside another one making it a requirement to open 2 or more files to mark as CLOSED. It requires discipline to make sure one doesn't miss one and I'd like to make it have less friction.

Also if a new task is created that actually blocks other tasks, one can from the cli after creating mark those tasks as blocked.

Require to be able to change 1+ tasks at a time to a single status.

### Flags

`--cascade` — When axing a task with this flag, all BLOCKED tasks that only have this task in REQUIRES get AXED too.
