# Inconsistent error handling and exit conventions

## Metadata
STATUS: OPEN
PRIORITY: 25
TAGS: [bug]

## Description

Error responses across the codebase are inconsistent: temp_alloc uses exit(1) with [FATAL], get_pwd_path uses exit(6), generate_huid returns NULL, read_file fails returns false. Some messages use [ERROR], some [FATAL], some [WARNING] with no clear convention.

Previous improvement task 22052026-100802 (CLOSED) partially addressed this but inconsistency remains. Decide on a single convention and apply everywhere.
