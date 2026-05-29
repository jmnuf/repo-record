# Tags are not parsed on read (list/view)

## Metadata
STATUS: CLOSED
PRIORITY: 60
TAGS: [bug]

## Description

Both command_list_tasks() (main.c:293-318) and command_view_task() (main.c:368-388) parse STATUS and PRIORITY from TASK.md but completely skip the TAGS line. Tags written at creation are never readable through the CLI — you have to cat the file directly.

## Resolution

### Changes Made:
- Added TAGS: line parsing in `command_list_tasks()` and `command_view_task()` that extracts tags between `[` and `]`, splitting by `, ` delimiter
- Tags are stored in the `Task.tags` dynamic array (`Tags` = `CIAO_DynamicArray(const char*)`)
- Tags display: `list` shows `STATUS(Ppriority, firsttag..)` format (first tag inline, `..` if more); `view` shows `TAGS: [tag1, tag2]` line
- `main.c:316-351` - TAGS parsing in `command_list_tasks()` & tags display in list output
- `main.c:425-457` - TAGS parsing in `command_view_task()` & tags display in view output
