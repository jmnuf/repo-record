# Improve error handling a bit

## Metadata
STATUS: CLOSED
PRIORITY: 60
TAGS: [ux, QoF]

## Description
There's some places where we are using assert(..) and it would be a nicer user experience to print out a proper error.

### generate_huid() - main.c:48-61
- `assert(n > 0)` -> `fprintf(stderr, ...)` + `return NULL` for snprintf failure when getting string size
- `assert(buf)` -> `fprintf(stderr, ...)` + `return NULL` for malloc failure
- `assert(n > 0)` -> `fprintf(stderr, ...)` + `return NULL` for snprintf failure when writing string
- Added NULL check at call site in `command_create_task()` (main.c:118)

### temp_alloc() - rr_temp.h:41
- `assert((TEMP_CAPACITY - _temp_index) >= size)` -> `fprintf(stderr, ...)` + `exit(1)` for temporary memory exhaustion

### temp_vsprintf() - rr_temp.h:61,64
- `assert(n >= 0)` -> `fprintf(stderr, ...)` + `exit(1)` for vsnprintf failure calculating size
- `assert(n >= 0)` -> `fprintf(stderr, ...)` + `exit(1)` for vsnprintf failure writing string

### Already fixed (no changes needed):
- list_tasks() - File open, fseek, ftell, fread, and readdir errno handling were already improved in previous refactors
- create_task() - mkdir return value already checked, no more exit(69) after fseek
- ensure_tasks_folder() - mkdir_if_not_exists() return value already checked
