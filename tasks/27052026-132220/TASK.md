# Actually decide on valid STATUS values and validate them

## Metadata
STATUS: THINKING
PRIORITY: 75
TAGS: [validation, refactor, ux, dx]

## Description

Valid statuses are:
- OPEN
- CLOSED
- AXED
- BLOCKED
- THINKING
- WIP

By default list should show all tasks that are not CLOSED and not AXED.

Everything that said RESEARCHING in the current codebase should be renamed to THINKING. RESEARCHING sounds too rigid as if one is on it currently, but I want it to feel more casual and still feel like it could after being in THINKING switch to OPEN or AXED.
