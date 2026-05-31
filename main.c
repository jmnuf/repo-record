#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <assert.h>
#include <dirent.h>

#include "rr_path.h"
#include "rr_temp.h"
#include "thirdparty/ciao.h"

const char *program_name;
const char *pwd_name;
#define shift(xs, xs_sz) (assert((xs_sz) > 0), (xs_sz)--, *(xs)++)
#define streq(a, b) (strcmp((a), (b)) == 0)
#define strneq(a, b) (strcmp((a), (b)) != 0)

#ifndef GIT_COMMIT_HASH
#define GIT_COMMIT_HASH "unknown"
#endif

#ifndef BUILD_TIME
#define BUILD_TIME "unknown"
#endif

#ifndef GIT_BRANCH
#define GIT_BRANCH "unknown"
#endif

#ifndef GIT_DIRTY
#define GIT_DIRTY 0
#endif

#ifndef BUILD_TYPE
#define BUILD_TYPE "unknown"
#endif

#if defined(__APPLE__)
#define BUILD_PLATFORM "MacOS"
#elif defined(_WIN32)
#define BUILD_PLATFORM "Windows"
#elif defined(__linux__)
#define BUILD_PLATFORM "Linux"
#else
#define BUILD_PLATFORM "Unknown"
#endif

const char *valid_statuses[] = {
    "OPEN",     /* Task is ready to be worked on */
    "CLOSED",   /* Task is done, resolved */
    "AXED",     /* Task will not be done (killed) */
    "BLOCKED",  /* Task is waiting on something (see REQUIRES field) */
    "THINKING", /* Task is being researched, explored, or pondered */
    "WIP",      /* Task is actively being worked on */
};
const size_t valid_statuses_count = sizeof(valid_statuses) / sizeof(valid_statuses[0]);

bool is_valid_status(const char *status) {
    for (size_t i = 0; i < valid_statuses_count; i++) {
        if (streq(valid_statuses[i], status)) return true;
    }
    return false;
}

void print_usage() {
  printf("Usage: %s <Command> ..\n", program_name);
  printf("Commands:\n");
  printf("    create [FLAGS] <title>   ----    Create a new open task. Aliased to 'new'\n");
  printf("    view <task-id>           ----    View the details of a specific task. Aliased to 'v'\n");
  printf("    list                     ----     List all non-closed tasks. Aliased to 'ls'\n");
  printf("    version                  ----     Print the program version. Aliased to '-v' and '--version'\n");
  printf("    help                     ----     Print this help message\n");
}

typedef struct {
  const char **items;
  size_t count;
} Args;
#define shift_arg(args) shift((args)->items, (args)->count)

typedef CIAO_DynamicArray(const char*) Tags;
typedef CIAO_DynamicArray(const char*) Descriptions;

typedef struct {
  const char *id;
  const char *title;
  const char *status;
  uint8_t priority;
  Tags tags;
  Tags requires;
} Task;

#define HUID_FMT_STRING "%02u%02u%04u-%02u%02u%02u"

const char *generate_huid(void) {
  time_t t = time(NULL);
  struct tm *tm = gmtime(&t);
  int n = snprintf(NULL, 0, HUID_FMT_STRING,
                   tm->tm_mday, tm->tm_mon + 1, tm->tm_year + 1900, tm->tm_hour, tm->tm_min, tm->tm_sec);
  if (n <= 0) {
    fprintf(stderr, "[ERROR] snprintf failed when trying to get string size\n");
    return NULL;
  }
  size_t buf_size = (size_t)n + 1;
  char *buf = malloc(buf_size);
  if (!buf) {
    fprintf(stderr, "[ERROR] malloc failed, out of memory\n");
    return NULL;
  }
  n = snprintf(buf, buf_size, HUID_FMT_STRING,
               tm->tm_mday, tm->tm_mon + 1, tm->tm_year + 1900, tm->tm_hour, tm->tm_min, tm->tm_sec);
  if (n <= 0) {
    fprintf(stderr, "[ERROR] snprintf failed when writing string\n");
    free(buf);
    return NULL;
  }
  return buf;
}

bool ensure_tasks_folder(void) {
  if (strneq(pwd_name, "tasks")) {
    if (!mkdir_if_not_exists("tasks")) return false;
  }
  return true;
}

bool read_file_into_memory(Ciao_Strut *st, const char *file_path) {
  FILE *f = fopen(file_path, "rb");
  if (!f) {
    fprintf(stderr, "[WARNING] Couldn't open file %s: %s\n", file_path, strerror(errno));
    return false;
  }
  if (fseek(f, 0, SEEK_END) < 0) {
    fprintf(stderr, "[ERROR] Failed to check end of file `%s`: %s\n", file_path, strerror(errno));
    fclose(f);
    return false;
  }
  long long m = ftell(f);
  if (st->cap - st->len < (size_t)m) {
    size_t ncap = st->len + m;
    if (!ciao_st_reserve_exact(st, ncap)) {
      fprintf(stderr, "[ERROR] Ran out of memory. Couldn't allocate %zu bytes\n", ncap);
      fclose(f);
      return false;
    }
  }
  rewind(f);
  fread(st->items + st->len, 1, m, f);
  if (ferror(f)) {
    // Technically this is not truly cross-platform cause it might happen that some OS doesn't
    // update errno after the read syscall but on Linux it should be fine so I don't care for now
    fprintf(stderr, "[ERROR] Failed to read file ('%s') into memory: %s\n", file_path, strerror(errno));
    fclose(f);
    return false;
  }
  st->len += (size_t)m;
  fclose(f); // Technically can fail but realistically shouldn't
  return true;
}


void print_list_usage(void) {
  printf("List command usage: %s list [FLAGS]\n", program_name);
  printf("Flags:\n");
  printf("    -a                -----     Print all tasks, including closed ones\n");
  printf("    -h                -----     Print this help message\n");
}

void print_view_usage(void) {
  printf("View command usage: %s view <task-id>\n", program_name);
  printf("Flags:\n");
  printf("    -h                -----     Print this help message\n");
}

void print_create_usage(void) {
  printf("Create command usage: %s create [FLAGS] <title>\n", program_name);
  printf("Flags:\n");
  printf("    -s <status>       -----     Set the status of this task (default: OPEN). Valid statuses: OPEN, CLOSED, AXED, BLOCKED, THINKING, WIP\n");
  printf("    -p <priority>     -----     Set the priority level of this task, number will be clamped between 0 and 100\n");
  printf("    -t <tag-name>     -----     Give a tag to this task, add many by providing multiple uses of this flag\n");
  printf("    -d <description>  -----     Add a description paragraph, can be used multiple times (each use is a new paragraph)\n");
  printf("    -h                -----     Print this help message\n");
}

const char *tasks_dir_path;

bool command_create_task(Args args) {
  const char *id = generate_huid();
  if (!id) return false;

  if (args.count == 0) {
    fprintf(stderr, "[ERROR] No title provided for task\n");
    print_create_usage();
    return false;
  }

  const char *task_folder = temp_sprintf("%s/%s", tasks_dir_path, id);
  const char *title = NULL;
  const char *status = "OPEN";
  uint8_t priority = 50;
  Tags tags = {0};
  Descriptions descriptions = {0};
  while (args.count > 0) {
    const char *arg = shift_arg(&args);

    if (arg[0] != '-') {
      if (title != NULL) {
        fprintf(stderr, "[ERROR] Title has already been specified as `%s` but attempted to redefine as `%s`\n", title, arg);
        return false;
      }
      title = arg;
      continue;
    }

    if (streq(arg, "-h") || streq(arg, "--help")) {
      print_create_usage();
      return true;
    }

    if (streq(arg, "-s") || streq(arg, "--status")) {
      if (args.count == 0) {
        fprintf(stderr, "[ERROR] Flag '%s' is missing status value. Valid statuses: OPEN, CLOSED, AXED, BLOCKED, THINKING, WIP\n", arg);
        return false;
      }
      arg = shift_arg(&args);
      if (!is_valid_status(arg)) {
        fprintf(stderr, "[ERROR] Invalid status '%s'. Valid statuses: OPEN, CLOSED, AXED, BLOCKED, THINKING, WIP\n", arg);
        return false;
      }
      status = arg;
      continue;
    }

    if (streq(arg, "-p") || streq(arg, "--priority")) {
      if (args.count == 0) {
        fprintf(stderr, "[ERROR] Flag '%s' is missing value between 0 and 100\n", arg);
        return false;
      }
      arg = shift_arg(&args);
      int p = atoi(arg);
      if (p < 0) p = 0;
      if (p > 100) p = 100;
      priority = (uint8_t)p;
      continue;
    }

    if (streq(arg, "-t") || streq(arg, "--tag")) {
      if (args.count == 0) {
        fprintf(stderr, "[ERROR] Flag '%s' is missing string value\n", arg);
        return false;
      }
      arg = shift_arg(&args);
      if (strchr(arg, ',') != NULL) {
        fprintf(stderr, "[ERROR] Tag cannot have a comma (',') in its name\n");
        return false;
      }
      if (!ciao_da_push(&tags, arg)) {
        fprintf(stderr, "[ERROR] Ran out of memory while listing tags\n");
        return false;
      }
      continue;
    }

    if (streq(arg, "-d") || streq(arg, "--description")) {
      if (args.count == 0) {
        fprintf(stderr, "[ERROR] Flag '%s' is missing string value\n", arg);
        return false;
      }
      arg = shift_arg(&args);
      if (!ciao_da_push(&descriptions, arg)) {
        fprintf(stderr, "[ERROR] Ran out of memory while adding description\n");
        return false;
      }
      continue;
    }

    fprintf(stderr, "[ERROR] Unknown flag passed to create command: %s\n", arg);
    print_create_usage();
    return false;
  }

  if (title == NULL) {
    if (args.count == 0) {
      fprintf(stderr, "[ERROR] No title provided for task\n");
      print_create_usage();
      return false;
    }
    title = shift_arg(&args);
  }

  if (!mkdir_if_not_exists(task_folder)) return false;
  const char *task_file_path = temp_sprintf("%s/TASK.md", task_folder);
  FILE *f = fopen(task_file_path, "wb");
  if (!f) {
    fprintf(stderr, "[ERROR] Failed to open task for writing `%s`: %s\n", task_file_path, strerror(errno));
    return false;
  }

  fprintf(f, "# %s\n\n", title);
  fprintf(f, "## Metadata\n");
  fprintf(f, "STATUS: %s\n", status);
  fprintf(f, "PRIORITY: %d\n", priority);
  fputs("TAGS: [", f);
  ciao_da_foreach(const char*, pTag, &tags) {
    const char *tag = *pTag;
    if (pTag > tags.items) fputs(", ", f);
    fputs(tag, f);
  }
  fputs("]\n\n", f);
  fputs("## Description", f);
  ciao_da_foreach(const char*, pDesc, &descriptions) {
    fputs("\n\n", f);
    fputs(*pDesc, f);
  }
  fputs("\n", f);

  fclose(f);

  printf("[INFO] Created task(%s):\n    Title: %s\n    Priority: %d\n    Status: `%s`\n", id, title, priority, status);
  return true;
}


// Sorting in descending order
int tasks_cmp_priority(const void *pA, const void *pB) {
  uint8_t a = ((Task*)pA)->priority;
  uint8_t b = ((Task*)pB)->priority;
  if (a < b) return  1;
  if (a > b) return -1;
  return 0;
}


// Task(22052026-093708)
bool command_list_tasks(Args args) {
  bool include_closed = false;
  while (args.count > 0) {
    const char *arg = shift_arg(&args);
    if (streq(arg, "-a")) {
      include_closed = true;
      continue;
    }
    if (streq(arg, "-h") || streq(arg, "--help")) {
      print_list_usage();
      return true;
    }
    fprintf(stderr, "[WARNING] Unknown flag: %s\n", arg);
  }

  DIR *tasks_dir = opendir(tasks_dir_path);
  if (!tasks_dir) {
    fprintf(stderr, "[ERROR] Failed to open tasks directory: %s\n", strerror(errno));
    return false;
  }
  struct dirent *entry;
  Ciao_Strut st = {0};
  CIAO_DynamicArray(Task) tasks = {0};
  for (;;) {
    st.len = 0;
    errno = 0;
    entry = readdir(tasks_dir);
    size_t save_point = temp_save();
    if (entry == NULL) break;
    if (entry->d_name[0] == '.') continue;

    Task task = {0};
    const char *task_id = temp_strdup(entry->d_name);
    task.id = task_id;
    const char *file_path = temp_sprintf("%s/%s/TASK.md", tasks_dir_path, task_id);
    if (!read_file_into_memory(&st, file_path)) {
      fprintf(stderr, "[WARNING] Skipping task %s\n", task_id);
      continue;
    }

    Ciao_Vista v = ciao_st_to_sv(&st);
    Ciao_Vista l = ciao_sv_chop_by_char(&v, '\n');
    if (ciao_sv_has_zstr_prefix(l, "# ")) ciao_sv_chop_left(&l, 2);
    l = ciao_sv_trim(l);
    task.title = temp_sprintf(CIAO_SV_Fmt, CIAO_SV_Arg(l));
    while (!ciao_sv_has_zstr_prefix(l, "## Description") && v.len > 0) {
      l = ciao_sv_chop_by_char(&v, '\n');
      l = ciao_sv_trim(l);
      if (l.len == 0) continue;

      if (ciao_sv_has_zstr_prefix(l, "STATUS:")) {
        ciao_sv_chop_by_char(&l, ':');
        l = ciao_sv_trim_left(l);
        const char *status = temp_sprintf(CIAO_SV_Fmt, CIAO_SV_Arg(l));
        task.status = status;
        continue;
      }

      if (ciao_sv_has_zstr_prefix(l, "PRIORITY:")) {
        ciao_sv_chop_by_char(&l, ':');
        l = ciao_sv_trim_left(l);
        const char *priority_str = temp_sprintf(CIAO_SV_Fmt, CIAO_SV_Arg(l));
        task.priority = atoi(priority_str);
        continue;
      }

      if (ciao_sv_has_zstr_prefix(l, "TAGS:")) {
        ciao_sv_chop_by_char(&l, ':');
        l = ciao_sv_trim_left(l);
        (void)ciao_sv_chop_by_char(&l, '[');
        if (l.len > 0 && l.data[l.len - 1] == ']') {
          ciao_sv_chop_right(&l, 1);
        }
        Ciao_Vista remaining = l;
        while (remaining.len > 0) {
          Ciao_Vista tag_sv;
          size_t comma_pos;
          if (ciao_sv_find_char(remaining, ',', &comma_pos)) {
            tag_sv = ciao_sv_slice(remaining, 0, comma_pos);
            remaining = ciao_sv_slice(remaining, comma_pos + 1, remaining.len);
            remaining = ciao_sv_trim_left(remaining);
          } else {
            tag_sv = remaining;
            remaining = ciao_sv_from_parts(remaining.data + remaining.len, 0);
          }
          tag_sv = ciao_sv_trim(tag_sv);
          if (tag_sv.len > 0) {
            const char *tag_str = temp_sprintf(CIAO_SV_Fmt, CIAO_SV_Arg(tag_sv));
            ciao_da_push(&task.tags, tag_str);
          }
        }
        continue;
      }

      if (ciao_sv_has_zstr_prefix(l, "REQUIRES:")) {
        ciao_sv_chop_by_char(&l, ':');
        l = ciao_sv_trim_left(l);
        Ciao_Vista remaining = l;
        while (remaining.len > 0) {
          Ciao_Vista req_sv;
          size_t comma_pos;
          if (ciao_sv_find_char(remaining, ',', &comma_pos)) {
            req_sv = ciao_sv_slice(remaining, 0, comma_pos);
            remaining = ciao_sv_slice(remaining, comma_pos + 1, remaining.len);
            remaining = ciao_sv_trim_left(remaining);
          } else {
            req_sv = remaining;
            remaining = ciao_sv_from_parts(remaining.data + remaining.len, 0);
          }
          req_sv = ciao_sv_trim(req_sv);
          if (req_sv.len > 0) {
            const char *req_str = temp_sprintf(CIAO_SV_Fmt, CIAO_SV_Arg(req_sv));
            ciao_da_push(&task.requires, req_str);
          }
        }
        continue;
      }
    }

    if (task.status == NULL) {
      fprintf(stderr, "[WARNING] Ignoring Task(%s) with no status\n", task.id);
      continue;
    }

    if (!is_valid_status(task.status)) {
      fprintf(stderr, "[WARNING] Task(%s) has unrecognized status '%s'\n", task.id, task.status);
    }

    if (!include_closed) {
      if (streq(task.status, "CLOSED") || streq(task.status, "AXED")) {
        temp_rewind(save_point);
        continue;
      }
    }

    ciao_da_push(&tasks, task);
  }
  if (errno != 0) {
    fprintf(stderr, "[ERROR] Failure while walking directory: %s\n", strerror(errno));
    closedir(tasks_dir);
    ciao_st_free(&st);
    return false;
  }
  closedir(tasks_dir);

  qsort(tasks.items, tasks.len, sizeof(*tasks.items), tasks_cmp_priority);
  ciao_da_foreach_const(Task, t, &tasks) {
    printf("%s/%s/TASK.md:1:1 %s(P%d", tasks_dir_path, t->id, t->status, t->priority);
    if (t->tags.len > 0) {
      printf(", %s", t->tags.items[0]);
      if (t->tags.len > 1) fputs("..", stdout);
    }
    printf(") - %s\n", t->title);
  }

  ciao_da_free(&tasks);
  ciao_st_free(&st);
  return true;
}


// TODO: Have way of changing what's visible and what isn't
bool command_view_task(Args args) {
  if (args.count > 0 && (streq(args.items[0], "-h") || streq(args.items[0], "--help"))) {
    print_view_usage();
    return true;
  }

  if (args.count == 0) {
    fprintf(stderr, "[ERROR] No task ID provided!");
    return false;
  }
  const char *id = shift_arg(&args);
  const char *file_path = temp_sprintf("%s/%s/TASK.md", tasks_dir_path, id);
  Ciao_Strut st = {0};
  if (!read_file_into_memory(&st, file_path)) {
    fprintf(stderr, "[ERROR] Failed to read task %s\n", id);
    ciao_st_free(&st);
    return false;
  }

  Task task = { .id = id };

  Ciao_Vista v = ciao_st_to_sv(&st);
  Ciao_Vista l = ciao_sv_chop_by_char(&v, '\n');
  if (ciao_sv_has_zstr_prefix(l, "# ")) ciao_sv_chop_left(&l, 2);
  l = ciao_sv_trim(l);
  task.title = temp_sprintf(CIAO_SV_Fmt, CIAO_SV_Arg(l));
  while (!ciao_sv_has_zstr_prefix(l, "## Description") && v.len > 0) {
    l = ciao_sv_chop_by_char(&v, '\n');
    l = ciao_sv_trim(l);
    if (l.len == 0) continue;

    if (ciao_sv_has_zstr_prefix(l, "STATUS:")) {
      ciao_sv_chop_by_char(&l, ':');
      l = ciao_sv_trim_left(l);
      const char *status = temp_sprintf(CIAO_SV_Fmt, CIAO_SV_Arg(l));
      task.status = status;
      continue;
    }

    if (ciao_sv_has_zstr_prefix(l, "PRIORITY:")) {
      ciao_sv_chop_by_char(&l, ':');
      l = ciao_sv_trim_left(l);
      const char *priority_str = temp_sprintf(CIAO_SV_Fmt, CIAO_SV_Arg(l));
      task.priority = atoi(priority_str);
      continue;
    }

      if (ciao_sv_has_zstr_prefix(l, "TAGS:")) {
        ciao_sv_chop_by_char(&l, ':');
        l = ciao_sv_trim_left(l);
        (void)ciao_sv_chop_by_char(&l, '[');
        if (l.len > 0 && l.data[l.len - 1] == ']') {
          ciao_sv_chop_right(&l, 1);
        }
        Ciao_Vista remaining = l;
        while (remaining.len > 0) {
          Ciao_Vista tag_sv;
          size_t comma_pos;
          if (ciao_sv_find_char(remaining, ',', &comma_pos)) {
            tag_sv = ciao_sv_slice(remaining, 0, comma_pos);
            remaining = ciao_sv_slice(remaining, comma_pos + 1, remaining.len);
            remaining = ciao_sv_trim_left(remaining);
          } else {
            tag_sv = remaining;
            remaining = ciao_sv_from_parts(remaining.data + remaining.len, 0);
          }
          tag_sv = ciao_sv_trim(tag_sv);
          if (tag_sv.len > 0) {
            const char *tag_str = temp_sprintf(CIAO_SV_Fmt, CIAO_SV_Arg(tag_sv));
            ciao_da_push(&task.tags, tag_str);
          }
        }
        continue;
      }

      if (ciao_sv_has_zstr_prefix(l, "REQUIRES:")) {
        ciao_sv_chop_by_char(&l, ':');
        l = ciao_sv_trim_left(l);
        Ciao_Vista remaining = l;
        while (remaining.len > 0) {
          Ciao_Vista req_sv;
          size_t comma_pos;
          if (ciao_sv_find_char(remaining, ',', &comma_pos)) {
            req_sv = ciao_sv_slice(remaining, 0, comma_pos);
            remaining = ciao_sv_slice(remaining, comma_pos + 1, remaining.len);
            remaining = ciao_sv_trim_left(remaining);
          } else {
            req_sv = remaining;
            remaining = ciao_sv_from_parts(remaining.data + remaining.len, 0);
          }
          req_sv = ciao_sv_trim(req_sv);
          if (req_sv.len > 0) {
            const char *req_str = temp_sprintf(CIAO_SV_Fmt, CIAO_SV_Arg(req_sv));
            ciao_da_push(&task.requires, req_str);
          }
        }
        continue;
      }
    }

    if (task.status != NULL && !is_valid_status(task.status)) {
      fprintf(stderr, "[WARNING] Task(%s) has unrecognized status '%s'\n", task.id, task.status);
    }

  printf("%s/%s/TASK.md:1:1 Task File\n", tasks_dir_path, task.id);
  printf("ID: %s\nTitle: %s\nSTATUS: %s\nPRIORITY: %u\nTAGS: [", task.id, task.title, task.status, task.priority);
  ciao_da_foreach(const char *, tag_ptr, &task.tags) {
    if (tag_ptr > task.tags.items) fputs(", ", stdout);
    fputs(*tag_ptr, stdout);
  }
  fputs("]\n", stdout);
  if (task.requires.len > 0) {
    fputs("REQUIRES: ", stdout);
    ciao_da_foreach(const char *, req_ptr, &task.requires) {
      if (req_ptr > task.requires.items) fputs(", ", stdout);
      fputs(*req_ptr, stdout);
    }
    fputc('\n', stdout);
  }
  if (ciao_sv_has_zstr_prefix(l, "## Description")) {
    l = ciao_sv_trim(v);
    if (l.len > 0) {
      fputs("Description:\n", stdout);
      for (size_t i = 0; i < l.len; ++i) fputc(l.data[i], stdout);
      fputc('\n', stdout);
    } else {
      fputs("No Description\n", stdout);
    }
  }

  ciao_st_free(&st);
  return true;
}


int main(int argc, const char **argv) {
  program_name = shift(argv, argc);
  pwd_name = get_pwd_name();
  if (streq(pwd_name, "tasks")) {
    tasks_dir_path = ".";
  } else {
    tasks_dir_path = "./tasks";
  }

  if (argc == 0) {
    fprintf(stderr, "[ERROR] No command provided\n");
    print_usage();
    return 1;
  }

  const char *command_name = shift(argv, argc);
  Args args = { .items = argv, .count = (size_t)argc };

  if (streq(command_name, "-h") || streq(command_name, "--help") || streq(command_name, "help")) {
    print_usage();
    return 0;
  }

  if (streq(command_name, "version") || streq(command_name, "-v") || streq(command_name, "--version")) {
    printf("Repo Record (%s)\n", BUILD_PLATFORM);
    printf("Build Type: %s\n", BUILD_TYPE);
    printf("Git Hash: %s\n", GIT_COMMIT_HASH);
    printf("Branch: %s\n", GIT_BRANCH);
    printf("Dirty: %s\n", GIT_DIRTY ? "yes" : "no");
    printf("UTC Build Time: %s\n", BUILD_TIME);
    return 0;
  }

  if (streq(command_name, "create") || streq(command_name, "new")) {
    if (!ensure_tasks_folder()) return 1;
    if (!command_create_task(args)) return 1;
    return 0;
  }

  if (streq(command_name, "ls") || streq(command_name, "list")) {
    if (!command_list_tasks(args)) return 1;
    return 0;
  }

  if (streq(command_name, "v") || streq(command_name, "view")) {
    if (!command_view_task(args)) return 1;
    return 0;
  }

  // Task(22052026-101115): Mark task as closed

  fprintf(stderr, "Unknown command provided: %s\n", command_name);
  print_usage();
  return 1;

  return 0;
}

#define CIAO_IMPLEMENTATION
#define CIAO_MEM_STDLIB
#include "thirdparty/ciao.h"

#define RR_IMPL
#include "rr_temp.h"
#include "rr_path.h"
