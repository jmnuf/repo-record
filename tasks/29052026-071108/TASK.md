# Auto-unblock tasks when REQUIRES are fulfilled

## Metadata
STATUS: BLOCKED
REQUIRES: 29052026-065544, 22052026-101115
PRIORITY: 40
TAGS: [feature, ux]

## Description

After the user is notified of potentially unblocked tasks (task 29052026-065544), if --auto-unblock is passed, automatically change their statuses instead of just notifying. If all REQUIRES tasks are CLOSED set status to OPEN. If any REQUIRES task is AXED set status to THINKING (needs human review). If some REQUIRES tasks are still OPEN/BLOCKED/etc, the task stays BLOCKED.
