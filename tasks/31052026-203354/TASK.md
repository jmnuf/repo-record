# view command prints '(null)' for missing STATUS field

## Metadata
STATUS: THINKING
PRIORITY: 5
TAGS: bug

## Description

If a TASK.md file is missing the STATUS metadata line, command_view_task prints 'STATUS: (null)' instead of a graceful message. Fix: check task.status before printing and print a friendly fallback like 'UNKNOWN'.
