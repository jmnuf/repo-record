# Be able to serve tasks as a web view

## Metadata
STATUS: BLOCKED
PRIORITY: 5
TAGS: [feature, QoL]
REQUIRES: 28052026-223055

## Description

Provided context written by Big Pickle.

Serve a local HTTP server that renders task information as an HTML page
viewable in a browser, making it easier to browse tasks without using
the CLI.

---

## Implementation Plan

### Overview

Add a new `serve` command (`rr serve [FLAGS]`) that starts a minimal
HTTP/1.0 server. The server listens on a configurable port (default
8080) and serves two endpoints:

| Endpoint | Description |
|----------|-------------|
| `GET /` | List all non-closed tasks (like `rr list` but as HTML) |
| `GET /<task-id>` | View a single task's full details (like `rr view`) |

### Required additions to `main.c`

#### 1. New includes

```c
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
```

All of these are POSIX standard headers available on Linux with no extra
dependencies. They provide the socket API needed for a basic TCP server.

#### 2. HTTP Server plumbing (`command_serve()`)

A minimal iterative (single-threaded) TCP server:

```
socket() → bind() → listen() → accept() loop
```

Each iteration:
1. Accept a connection → get client file descriptor
2. Read request bytes into a buffer (fixed size, e.g. 4096)
3. Parse the request line to determine the path
4. Route to the appropriate handler
5. Send an HTTP response (status line + headers + body)
6. Close the connection

No threading, no non-blocking I/O, no connection pooling. This keeps
the implementation short (~50 lines for the server loop).

#### 3. HTTP Request parsing (minimal)

Only needs to handle:
- `GET / HTTP/1.0` or `GET / HTTP/1.1` → home page
- `GET /<task-id> HTTP/1.x` → task detail page
- Anything else → 404 response

Parsing can be done with simple string operations (strstr, strncmp, etc.)
since the request is small and we only care about the request line.

#### 4. HTML generation helpers

Two functions that output HTML into a `Ciao_Strut` or directly to the
socket:

- **`serve_index(int client_fd)`** — Reuses the existing task listing
  logic from `command_list_tasks()` but renders HTML instead of plain
  text. Outputs a `<table>` or `<ul>` with task title, status, and
  priority, linking to the detail page.

- **`serve_task(int client_fd, const char *task_id)`** — Reuses the
  existing task viewing logic from `command_view_task()` but renders
  as HTML.

For both, HTML is generated via `dprintf(client_fd, ...)` (POSIX) or
via `ciao_st_*` / `write()`. A minimal HTML page structure:

```html
<!DOCTYPE html>
<html>
<head><title>rr tasks</title></head>
<body>
  <h1>Tasks</h1>
  <ul>
    <li><a href="/<id>">Title</a> (P<priority>) [<status>]</li>
    ...
  </ul>
</body>
</html>
```

#### 5. Response helpers

```c
void send_response(int fd, int status_code, const char *status_text,
                   const char *content_type, const char *body);
```

Builds and sends a complete HTTP response:

```
HTTP/1.0 <status_code> <status_text>\r\n
Content-Type: <content_type>\r\n
Content-Length: <len>\r\n
Connection: close\r\n
\r\n
<body>
```

#### 6. CLI dispatch

Add a new branch in `main()`:

```c
if (streq(command_name, "serve")) {
    if (!command_serve(args)) return 1;
    return 0;
}
```

### Extra features (optional, post-MVP)

- `--port <n>` flag to configure the port
- `--open` flag to auto-open the browser (via `xdg-open` on Linux)
- Inline `<style>` block for basic visual polish
- `GET /tasks` as redirect or alias for `/`
- Show closed tasks with a strikethrough or "closed" badge
- Serve a `/style.css` asset from memory for better organization

### Not in scope (for this task)

- JavaScript/JS frameworks — not needed for a read-only browse view
- JSON API — can be its own task if desired later
- TLS/HTTPS — overkill for localhost-only usage
- Concurrent connections — fine for a personal tool on localhost
- Persistent connections — HTTP/1.0 `Connection: close` is simplest
- File watching / live reload — not worth the complexity

---

## Viability Assessment

### Can this be done without extra dependencies?

**Yes, easily.** The POSIX socket API is part of glibc on Linux, so
`<sys/socket.h>`, `<netinet/in.h>`, etc. are available with no
additional libraries. The Ciao utility library (already vendored)
handles string building and views, which is sufficient for assembling
HTTP responses and HTML.

### Can this be done without being overly complex on the C side?

**Yes.** The HTTP server can be a minimal ~50-line event loop with a
simple accept-handle-close pattern. HTTP/1.0 request parsing for
`GET <path>` is a `strncmp` / `strstr` call on the first line. HTML
is just `dprintf` with a `<body>` wrapper around the existing task
data. No state machine, no streaming, no chunked encoding, no routing
framework needed.

Rough line count estimate for the feature:

| Component | Lines |
|-----------|-------|
| New includes + constants | ~10 |
| `send_response()` helper | ~15 |
| HTML page wrapper | ~10 |
| `serve_index()` | ~40 |
| `serve_task()` | ~40 |
| HTTP parse + route | ~30 |
| `command_serve()` server loop | ~50 |
| CLI dispatch | ~5 |
| **Total** | **~200** |

### Potential pitfalls

- **Port already in use** — Check `bind()` return value and print a
  clear error message with the port number.
- **Large request bodies** — Not relevant for GET-only.
- **Path traversal** — We must validate that `<task-id>` only contains
  safe characters (alphanumeric + hyphens) to avoid `/../../etc/passwd`
  style attacks.
- **Zombie processes** — No forking, so not an issue.
- **Socket lingering** — `close()` is sufficient for HTTP/1.0 with
  `Connection: close`.

### Closing Thoughts
The minimal POSIX-socket approach is the best fit for the project's
current spirit: zero-dependency C with a small, hackable codebase.
