# Actually decide on valid STATUS values and validate them

## Metadata
STATUS: OPEN
PRIORITY: 75
TAGS: [refactor, validation, ux, dx]

## Description

### Valid Statuses

```
OPEN       — Task is ready to be worked on
CLOSED     — Task is done, resolved
AXED       — Task will not be done (killed)
BLOCKED    — Task is waiting on something (see REQUIRES field)
THINKING   — Task is being researched, explored, or pondered (replaces old RESEARCHING)
WIP        — Task is actively being worked on
```

### Status Transitions

Transitions are user-defined — the CLI does not enforce a rigid state machine. The only exception: a task with `BLOCKED` status should only be switchable out of BLOCKED if all tasks listed in its `REQUIRES` field are `CLOSED` or `AXED` or the `BLOCKED` task is switching to `AXED`.

### REQUIRES Metadata Field

Add an optional `REQUIRES: <id1>, <id2>, ...` field to task metadata. Not shown in list view — only visible in view output. Allows a task to declare what it depends on.

A companion task should be created (blocked by this one) for: after a user sets a task to `CLOSED` or `AXED`, check if any `BLOCKED` tasks list it in `REQUIRES` and notify the user which tasks could be unblocked. The user decides whether to switch the status themselves.

### Default List Filter

`command_list_tasks()` currently skips `CLOSED` — extend to also skip `AXED`. Delegated to task 22052026-093708 for a more general filtering solution in the future.

### CLI Changes

- Remove the `--researching` flag from `create`; add a generic `-s <status>` flag instead.
- `command_list_tasks()`: extend CLOSED skip to also skip AXED (`main.c:348`).

### Validation Rules

- **On create/edit (write):** Validate the status against the valid set. Cancel the operation if invalid.
- **On view/list (read):** Only warn if status is unrecognized — don't refuse to show the task.

### Codebase Rename

Rename `RESEARCHING` → `THINKING` everywhere. Current references:
- `main.c:162` — `--researching` flag (to be removed in favor of `-s`)
- `tasks/28052026-223056/TASK.md` — color mapping for `RESEARCHING`
- `tasks/22052026-093708/TASK.md` — `--status` filter example

When updating `main.c`, define the valid statuses as an array with inline comments for what each status represents spiritually (as listed above).
