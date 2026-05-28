# Add querying system

## Metadata
STATUS: OPEN
PRIORITY: 40
TAGS: [QoF]

## Description
An ability to query tasks while listing them would help a lot for finding specific tasks. Helps since we don't display tags by default so this can help by making it possible to filter tags in & out plus also being able to ignore certain priority levels.

Maybe something similar to SQL could be nice but not entirely sure.

This task should also add a `--order asc|desc` flag to control sort direction (currently list always sorts by priority descending).

Extension of this task is [Custom SQL-like query language](../27052026-121957/TASK.md)

## Thoughts from big-pickle

I'd recommend **CLI flags** over a SQL-like DSL for this project. Reasons:

1. **Consistency** — The existing codebase already uses flags (`-p`, `-t`, `--researching`). A new query language would be an outlier.
2. **Discoverability** — Flags show up in `--help`. A DSL requires docs/memorization.
3. **Simplicity** — Writing a parser in C is more work than flag parsing, which is already a solved pattern in this codebase.
4. **Composability** — Flags compose naturally: `rr list --tag bug --tag urgent --min-priority 30 --status OPEN`

### Proposed flags for `list` command:

| Flag | Description |
|------|-------------|
| `-t, --tag <name>` | Include tasks with this tag (repeatable; OR within, AND with other filters) |
| `--not-tag <name>` | Exclude tasks with this tag (repeatable) |
| `--min-priority <n>` | Minimum priority (inclusive) |
| `--max-priority <n>` | Maximum priority (inclusive) |
| `--status <s>` | Filter by status (e.g. `OPEN`, `RESEARCHING`, `CLOSED`) |
| `--sort <field>` | Sort field: `priority`, `id`, `title` (default: `priority`) |
| `--order <asc\|desc>` | Sort direction (default: `desc`) |

### Extension path

If a query DSL is wanted later, a `--filter <expr>` flag could be layered on top without breaking the simpler flags. Something like:

```
rr list --filter 'tag:bug,!feature priority>=30 status:OPEN'
```

But for now, dedicated flags give the best ROI — easy to implement, easy to use, easy to help-document.

### Steelman Against Flags
Here are the points in favor of a SQL-like query DSL over the proposed flags approach:

1. **Greater expressiveness** — A DSL handles arbitrary boolean nesting (e.g. `(tag:bug OR tag:urgent) AND priority>=30 AND NOT status:CLOSED`). Flags can't express grouped OR — the proposed `--tag bug --tag urgent` is AND-within, OR-across, which is inflexible.

2. **Brevity on the command line** — `rr list 'priority>=30 status:OPEN tag:bug|urgent'` is far shorter and more scannable than `rr list --tag bug --tag urgent --min-priority 30 --status OPEN`.

3. **Scriptability** — A single query string is trivially stored in a variable, alias, or config file. A 4–6 flag invocation is not — it must be wrapped in a shell function or script.

4. **Future-proofing** — Adding a new filter dimension (date, assignee, custom fields) is one grammar extension in the DSL vs. one new CLI flag every time, avoiding flag combinatorics and a growing `--help` wall.

5. **User expectation** — Developers who use Jira, GitHub issue search, Google, or SQL already think in query-language terms. A `--filter` flag with a familiar syntax has a shallower learning curve than memorizing 7+ flag names.

6. **Negation groups** — DSL handles complex negatives cleanly (`NOT (tag:feature OR tag:docs)`). The flags proposal only supports flat `--not-tag` per tag, with no way to negate groups of conditions.

**Signed-off-by:** big-pickle
