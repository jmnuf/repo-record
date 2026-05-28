# Be able to edit/update a task from CLI

## Metadata
STATUS: OPEN
PRIORITY: 40
TAGS: [feature]

## Description

Currently there is no way to modify a task's title, description, or tags after creation. Add an edit command: rr edit <id> [--title ...] [--desc ...] [--tag ...] [--priority N] [--status ...]

Should read the existing TASK.md, apply changes, and write it back. Allows multiple edits in one invocation.
