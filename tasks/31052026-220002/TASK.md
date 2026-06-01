# Trim trailing whitespace from parsed metadata values

## Metadata
STATUS: OPEN
PRIORITY: 50
TAGS: bug

## Description

The parser does `trim_left` on metadata values after the colon, but not `trim`, so trailing whitespace on the value is preserved. For example, `STATUS: OPEN  ` stores `"OPEN  "` as the status, which then fails the `is_valid_status` check.

### Affected code paths

In `main.c`, at the lines that parse each metadata field:

- **STATUS** (line 409): `ciao_sv_trim_left(l)` — should be `ciao_sv_trim(l)`
- **PRIORITY** (line 417): `ciao_sv_trim_left(l)` — should be `ciao_sv_trim(l)`
- **TAGS** (line 424): passes `l` directly to `parse_comma_list_into`; that function already trims each item via `ciao_sv_trim(item)` on line 100, so TAGS is unaffected.
- **REQUIRES** (line 431): same as TAGS — `parse_comma_list_into` already trims, so REQUIRES is unaffected.

### Fix

Change `ciao_sv_trim_left(l)` → `ciao_sv_trim(l)` on lines 409 and 417 in `main.c`.
