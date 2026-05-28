# No path traversal protection for view command

## Metadata
STATUS: OPEN
PRIORITY: 15
TAGS: [bug]

## Description

command_view_task() at main.c:353 opens tasks_dir_path/<id>/TASK.md without validating the task ID. An ID like ../../etc/passwd could read arbitrary files from the filesystem.

Fix: validate task ID format (only alphanumeric + hyphens) before constructing the file path. Also applies to any future command that takes a task ID.
