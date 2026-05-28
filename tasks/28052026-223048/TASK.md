# Tags are not parsed on read (list/view)

## Metadata
STATUS: OPEN
PRIORITY: 60
TAGS: [bug]

## Description

Both command_list_tasks() (main.c:293-318) and command_view_task() (main.c:368-388) parse STATUS and PRIORITY from TASK.md but completely skip the TAGS line. Tags written at creation are never readable through the CLI — you have to cat the file directly.

To fix: add TAGS: line parsing in both functions, storing into a Task.tags field, then display in list/view output.
