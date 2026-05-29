# Notify user of potentially unblocked tasks when closing/axing

## Metadata
STATUS: BLOCKED
REQUIRES: 27052026-132220
PRIORITY: 50
TAGS: [feature, ux, dx]

## Description

After a user sets a task to CLOSED or AXED via the CLI, check if any BLOCKED tasks list it in their REQUIRES field. If so, print a notification listing which tasks could be unblocked. The user then decides whether to switch the status themselves — do not auto-unblock.

