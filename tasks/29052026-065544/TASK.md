# Notify user of potentially unblocked tasks when closing/axing

## Metadata
STATUS: BLOCKED
REQUIRES: 27052026-132220
PRIORITY: 50
TAGS: [feature, ux, dx]

## Description

After a user sets a task to CLOSED or AXED via the CLI, check if any BLOCKED tasks list it in their REQUIRES field. If so, print a notification listing which tasks could be unblocked. The user then decides whether to switch the status themselves — do not auto-unblock.

Have a specific flag for auto-unblocking. If all tasks in REQUIRES metadata field are CLOSED then the status is set to OPEN but if even one of the is set to AXED then set the status to THINKING since it should be checked whether it gets AXED in consequence.
Maybe have the flag be `--auto-unblock`? Not sure about it

Have a specific flag for waterfalling AXED. If the user sets a task to AXED and passes this flag, then all BLOCKED tasks that only have this task in REQUIRES will be AXED.
Maybe have the flag be `--waterfall`? Not sure about it

