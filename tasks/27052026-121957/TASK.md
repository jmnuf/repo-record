# Custom SQL-like query language

## Metadata
STATUS: BLOCKED
PRIORITY: 25
TAGS: [QoL]
REQUIRES: 22052026-093708

## Description

Extends from [Add querying system](../22052026-093708/TASK.md)

Implements a custom SQL-like query language for querying tasks, extending from the "Add querying system" task (`22052026-093708`). Rather than (or in addition to) the CLI flags suggested by big-pickle, this task focuses on building a DSL-based `--filter` / `--query` expression language.

### Grammar & Syntax

```
query       -> expression (whitespace expression)*
expression  -> grouping | comparison | tag_expr | negation
grouping    -> '(' expression ')'
comparison  -> field op value
field       -> 'priority' | 'status' | 'title' | 'id'
op          -> '>=' | '<=' | '>' | '<' | '==' | '!='
value       -> number | string | word
tag_expr    -> 'tag:' word | 'tag:' word ('|' word)*
negation    -> 'NOT' expression
```

Examples:
- `tag:bug,!feature priority>=30 status:OPEN`
- `(tag:bug OR tag:urgent) AND priority>=30 AND NOT status:CLOSED`
- `priority>=20 tag:ux`

### Implementation Plan

1. **Lexer** (`lexer.c` / `lexer.h`) — Tokenize the query string into tokens (WORD, NUMBER, OP, LPAREN, RPAREN, COLON, PIPE, NOT, AND, OR, EOF).
2. **Parser** (`parser.c` / `parser.h`) — Recursive-descent parser that builds an AST (filter tree) from tokens. Support operator precedence: `NOT` > `AND` > `OR`.
3. **Evaluator** — Walk the AST against a task's metadata to return a boolean pass/fail.
4. **Integration** — Add `--filter` / `--query` flag to the `rr list` command. If provided, only tasks matching the filter expression are printed.
5. **Error handling** — Print descriptive parse errors pointing to where parsing failed.
6. **Memory** — Use the existing `temp_alloc` arena for AST nodes since they're ephemeral (per-query).
