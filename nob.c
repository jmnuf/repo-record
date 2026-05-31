#define NOB_IMPLEMENTATION
#include "thirdparty/nob.h"

#define BUILD_FOLDER "./build/"

Cmd cmd = {0};
const char *program_name;

void print_usage() {
  printf("Usage: %s [FLAGS] [run [..RUN_ARGS]]\n", program_name);
  printf("    run        ---        Run built executable\n");
  printf("Flags:\n");
  printf("    -B         ---        Force re-building\n");
  printf("    -g         ---        Include debug information\n");
}

#if defined(_MSC_VER) && !defined(__clang__)
#  define cc_debug_info(cmd) cmd_append(cmd, "/DEBUG")
#else
#  define cc_debug_info(cmd) cmd_append(cmd, "-ggdb")
#endif


int main(int argc, char **argv) {
  NOB_GO_REBUILD_URSELF(argc, argv);
  program_name = shift(argv, argc);

  bool should_run = false;
  bool force_rebuild = false;
  bool with_debug_info = false;
  bool release_build = false;
  while (argc > 0) {
    const char *arg = shift(argv, argc);

    if (strcmp(arg, "-B") == 0) {
      force_rebuild = true;
      continue;
    }

    if (strcmp(arg, "-g") == 0) {
      with_debug_info = true;
      continue;
    }

    if (strcmp(arg, "--release") == 0) {
      release_build = true;
      continue;
    }

    if (strcmp(arg, "run") == 0) {
      should_run = true;
      break;
    }

    nob_log(WARNING, "Unknown argument, ignoring it: '%s'", arg);
  }

  if (!mkdir_if_not_exists(BUILD_FOLDER)) return 1;

  const char *input_paths[] = {
    "main.c",
    "rr_temp.h",
    "rr_path.h",
  };
  const size_t input_paths_count = sizeof(input_paths)/sizeof(input_paths[0]);

  // Get git commit hash for version embedding
  const char *git_commit_hash = "unknown";
  Nob_String_Builder sb = {0};

  {
    cmd_append(&cmd, "git", "rev-parse", "HEAD");
    if (cmd_run(&cmd, .stdout_sb = &sb)) {
      if (sb.count > 0) {
        String_View sv = sb_to_sv(sb);
        printf(SV_Fmt, SV_Arg(sv));
        fflush(stdout);
        sv = sv_trim(sv);
        git_commit_hash = temp_sprintf(SV_Fmt, SV_Arg(sv));
      }
    }
    sb.count = 0;
  }

  // Get git branch
  const char *git_branch = "unknown";
  {
    cmd_append(&cmd, "git", "rev-parse", "--abbrev-ref", "HEAD");
    if (cmd_run(&cmd, .stdout_sb = &sb)) {
      if (sb.count > 0) {
        String_View sv = sb_to_sv(sb);
        sv = sv_trim(sv);
        if (sv.count > 0) git_branch = temp_sprintf(SV_Fmt, SV_Arg(sv));
      }
    }
    sb.count = 0;
  }

  // Check if tree is dirty
  bool git_dirty = false;
  {
    cmd_append(&cmd, "git", "status", "--porcelain");
    if (cmd_run(&cmd, .stdout_sb = &sb)) {
      if (sb.count > 0) {
        String_View sv = sv_trim(sb_to_sv(sb));
        git_dirty = sv.count > 0;
      }
    }
    sb.count = 0;
  }

  // Get build time in UTC
  char build_time_buf[64];
  {
    time_t t = time(NULL);
    struct tm *tm = gmtime(&t);
    strftime(build_time_buf, sizeof(build_time_buf), "%d/%m/%Y %H:%M:%S", tm);
  }

  // Determine build type
  const char *build_type;
  if (with_debug_info && release_build) {
    build_type = "optimized debug";
  } else if (with_debug_info) {
    build_type = "debug";
  } else if (release_build) {
    build_type = "release";
  } else {
    build_type = "dev";
  }

  const char *output_path = BUILD_FOLDER"rr";
  if (with_debug_info) {
    if (release_build) {
      output_path = temp_sprintf("%s.optimized.debug", output_path);
    } else {
      output_path = temp_sprintf("%s.debug", output_path);
    }
  } else if (!release_build) {
    output_path = temp_sprintf("%s.dev", output_path);
  }
  if (force_rebuild || needs_rebuild(output_path, input_paths, input_paths_count)) {
    cmd_append(&cmd, "cc");
    cmd_append(&cmd, "-Wall", "-Wextra");

    cmd_append(&cmd, "-std=c99");
    cmd_append(&cmd, temp_sprintf("-DGIT_COMMIT_HASH=\"%s\"", git_commit_hash));
    cmd_append(&cmd, temp_sprintf("-DBUILD_TIME=\"%s\"", build_time_buf));
    cmd_append(&cmd, temp_sprintf("-DGIT_BRANCH=\"%s\"", git_branch));
    cmd_append(&cmd, temp_sprintf("-DGIT_DIRTY=%d", git_dirty ? 1 : 0));
    cmd_append(&cmd, temp_sprintf("-DBUILD_TYPE=\"%s\"", build_type));
    if (release_build) cmd_append(&cmd, "-O3");

    if (with_debug_info) {
      cmd_append(&cmd, "-fsanitize=address,undefined");
      cc_debug_info(&cmd);
    }

    cmd_append(&cmd, "-o", output_path);
    cmd_append(&cmd, "main.c");

    if (!cmd_run(&cmd)) return 1;
  }
  nob_log(INFO, "Unit %s is up to date", output_path);

  if (should_run) {
    cmd_append(&cmd, output_path);
    for (size_t i = 0; i < argc; ++i) {
      cmd_append(&cmd, argv[i]);
    }

    cmd_run(&cmd); // Build system doesn't care about executable failure. Nob will log run failure anyways
  }

  return 0;
}

