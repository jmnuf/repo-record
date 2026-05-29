# Open task in editor

## Metadata
STATUS: THINKING
PRIORITY: 40
TAGS: [feature, QoL]

## Description

We should have an open command that requires an ID and optionally an editor to open the file with. We won't complicate it just do a system() call that does `<editor> <task-file-path>`.

Command syntax: `rr open <id> [<editor>]`

### Editors
Default editor is vim if none is specified.

If `emacs` is specified attempt to use `emacsclient -n` to connect to an existing emacs instance.
Maybe check if VS Code has something similar, also would VS Code be detected as vsc, code or how?
Look into supporting Cursor as well.
