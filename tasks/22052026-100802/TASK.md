# Improve error handling a bit

## Metadata
STATUS: OPEN
PRIORITY: 60
TAGS: [ux, QoF]

## Description
There's some places where we are using assert(..) and it would be a nicer user experience to print out a proper error.

### generate_huid() - main.c:55-62
- Line 55: `assert(n > 0)` - snprintf failure when getting string size
- Line 58: `assert(buf)` - malloc failure
- Line 61: `assert(n > 0)` - snprintf failure when writing string

### temp_alloc() - rr_temp.h:41
- Line 41: `assert((TEMP_CAPACITY - _temp_index) >= size)` - temporary memory exhaustion

### temp_vsprintf() - rr_temp.h:61,64
- Line 61: `assert(n >= 0)` - vsnprintf failure calculating size
- Line 64: `assert(n >= 0)` - vsnprintf failure writing string

### list_tasks() - main.c:211-303
- Line 236-239: File open failure for task files (has warning but could be improved)
- Line 240-244: fseek failure
- Line 247: ftell result (assert comment references this)
- Line 248-251: fread failure (comment notes this should be checked)
- Line 287-292: readdir errno handling

### create_task() - main.c:92-199
- Line 174: mkdir failure for task folder (return value not checked)
- Line 244: exit(69) after fseek failure (harsh exit, should return error)

### ensure_tasks_folder() - main.c:65-70
- Line 67: mkdir_if_not_exists() return value not checked
