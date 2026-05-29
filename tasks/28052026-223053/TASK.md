# Be able to edit/update a task from CLI

## Metadata
STATUS: BLOCKED
PRIORITY: 40
TAGS: [feature]
REQUIRES: 27052026-132220, 27052026-132339, 27052026-074228

## Description

Currently there is no way to modify a task's title, description, or tags after creation. Add an edit command: rr edit <id> [--title ...] [--desc ...] [--tag ...] [--priority N] [--status ...]

Should read the existing TASK.md, apply changes, and write it back. Allows multiple edits in one invocation.
