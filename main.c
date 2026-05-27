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

void print_usage() {
  printf("Usage: %s <Command> ..\n", program_name);
  printf("Commands:\n");
  printf("    create [FLAGS] <title>   ----    Create a new task\n");
  printf("    ls,list                  ----    List tasks\n");
  printf("    help                     ----    Print this help message\n");
}

typedef struct {
  const char **items;
  union {
    size_t count;
    size_t len;
  };
} Args;
#define shift_arg(args) shift((args)->items, (args)->count)

typedef CIAO_DynamicArray(const char*) Tags;

typedef struct {
  const char *id;
  const char *title;
  const char *status;
  uint8_t priority;
  Tags tags;
} Task;

#define HUID_FMT_STRING "%02u%02u%04u-%02u%02u%02u"

const char *generate_huid(void) {
  time_t t = time(NULL);
  struct tm *tm = gmtime(&t);
  int n = snprintf(NULL, 0, HUID_FMT_STRING,
                   tm->tm_mday, tm->tm_mon + 1, tm->tm_year + 1900, tm->tm_hour, tm->tm_min, tm->tm_sec);
  assert(n > 0 && "snprintf failed when trying to get string size, D:");
  size_t buf_size = (size_t)n + 1;
  char *buf = malloc(buf_size);
  assert(buf && "malloc failed, out of memory D:");
  n = snprintf(buf, buf_size, HUID_FMT_STRING,
               tm->tm_mday, tm->tm_mon + 1, tm->tm_year + 1900, tm->tm_hour, tm->tm_min, tm->tm_sec);
  assert(n > 0 && "snprintf failed when writing string, D:");
  return buf;
}

bool ensure_tasks_folder(void) {
  if (strneq(pwd_name, "tasks")) {
    if (!mkdir_if_not_exists("tasks")) return false;
  }
  return true;
}


void print_create_usage(void) {
  printf("Create command usage: %s create [FLAGS] <title>\n", program_name);
  printf("Flags:\n");
  printf("    -p <priority>     -----     Set the priority level of this task, number will be clamped between 0 and 100\n");
  printf("    -t <tag-name>     -----     Give a tag to this task, add many by providing multiple uses of this flag\n");
  printf("    --researching     -----     Create the task as one currently needing research or being researched\n");
  printf("    -h                -----     Print this help message\n");
}

const char *get_tasks_folder_path() {
  const char *path;
  if (streq(pwd_name, "tasks")) {
    path = ".";
  } else {
    path = "./tasks";
  }
  return path;
}

bool command_create_task(Args args) {
  const char *id = generate_huid();

  const char *base_dir = get_tasks_folder_path();

  if (args.count == 0) {
    fprintf(stderr, "[ERROR] No title provided for task\n");
    print_create_usage();
    return false;
  }

  const char *task_folder = temp_sprintf("%s/%s", base_dir, id);
  const char *title = NULL;
  const char *status = "OPEN";
  uint8_t priority = 50;
  Tags tags = {0};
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

    if (streq(arg, "--researching")) {
      status = "RESEARCHING";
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
  fputs("## Description\n", f);

  fclose(f);

  printf("[INFO] Created task(%s):\n    Title: %s\n    Priority: %d\n    Status: `%s`\n", id, title, priority, status);
  return true;
}


int tasks_cmp_priority(const void *pA, const void *pB) {
  uint8_t a = ((Task*)pA)->priority;
  uint8_t b = ((Task*)pB)->priority;
  if (a < b) return  1;
  if (a > b) return -1;
  return 0;
}


// Task(22052026-093708)
bool command_list_tasks(void) {
  const char *tasks_path = get_tasks_folder_path();
  DIR *tasks_dir = opendir(tasks_path);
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
    const char *file_path = temp_sprintf("%s/%s/TASK.md", tasks_path, task_id);
    FILE *f = fopen(file_path, "rb");
    if (!f) {
      fprintf(stderr, "[WARNING] Skipping task %s, couldn't open task file: %s\n", task_id, strerror(errno));
      temp_rewind(save_point);
      continue;
    }
    if (fseek(f, 0, SEEK_END) < 0) {
      fprintf(stderr, "[ERROR] Failed to check end of file `%s`: %s\n", file_path, strerror(errno));
      fclose(f);
      ciao_st_free(&st);
      exit(69);// Task(22052026-100802)
    }
    long long m = ftell(f);
    assert(ciao_st_reserve_exact(&st, m) && "Out of RAM!"); // Task(22052026-100802)
    rewind(f);
    fread(st.items, 1, m, f);// Task(22052026-100802) - Should also check this just in case
    st.len = (size_t)m;
    fclose(f);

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
    }

    if (task.status == NULL || streq(task.status, "CLOSED")) {
      temp_rewind(save_point);
      continue;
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
    printf("%s/%s/TASK.md:1:1 %s(P%d) - %s\n", tasks_path, t->id, t->status, t->priority, t->title);
  }

  ciao_da_free(&tasks);
  ciao_st_free(&st);
  return true;
}


int main(int argc, const char **argv) {
  program_name = shift(argv, argc);
  pwd_name = get_pwd_name();

  if (argc == 0) {
    fprintf(stderr, "[ERROR] No command provided\n");
    print_usage();
    return 1;
  }

  const char *command_name = shift(argv, argc);

  if (streq(command_name, "-h") || streq(command_name, "--help") || streq(command_name, "help")) {
    print_usage();
    return 0;
  }

  if (streq(command_name, "create")) {
    if (!ensure_tasks_folder()) return 1;
    Args args = { .items = argv, .count = (size_t)argc };
    if (!command_create_task(args)) return 1;
    return 0;
  }

  if (streq(command_name, "ls") || streq(command_name, "list")) {
    if (!command_list_tasks()) return 1;
    return 0;
  }

  // Task(22052026-100949): View individual task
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
