# Document that metadata fields must appear before '## Description'

## Metadata
STATUS: THINKING
PRIORITY: 5
TAGS: docs

## Description

The parser only reads STATUS, PRIORITY, TAGS, and REQUIRES before the '## Description' header. Any metadata placed after Description is silently ignored. Add a note to the TASK.md template or spec documenting this ordering requirement.
