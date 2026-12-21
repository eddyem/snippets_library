# `usefull_macros` (Snippets Library)

A lightweight, dependency-free C library providing essential utilities for Linux systems
programming: command-line and configuration file parsing, thread-safe ring buffers, IPv4/UNIX
socket servers with built-in HTTP GET/POST parsing, non-canonical serial port I/O with custom
baudrates, daemonization, logging, FIFO/LIFO lists, and memory-mapped file helpers.

**Version:** 0.3.6  
**Author:** Edward V. Emelianov (<edward.emelianoff@gmail.com>, <eddy@sao.ru>)  
**License:** GPLv3+  
**Repository:** [github.com/eddyem/snippets_library](https://github.com/eddyem/snippets_library)

---

## Table of Contents

1. [Features](#features)
2. [Installation](#installation)
    - [Building from source](#building-from-source)
    - [CMake options](#cmake-options)
    - [Linking](#linking)
3. [Quick Start](#quick-start)
4. [Module Reference](#module-reference)
    - [Initialization & Locale](#initialization--locale)
    - [Colored Terminal Output](#colored-terminal-output)
    - [Error & Warning Macros](#error--warning-macros)
    - [Memory Management](#memory-management)
    - [String Utilities](#string-utilities)
    - [Number Conversion](#number-conversion)
    - [Console / Terminal I/O](#console--terminal-io)
    - [Logging](#logging)
    - [Command-line Argument Parsing](#command-line-argument-parsing)
    - [Configuration Files](#configuration-files)
    - [Daemon Support](#daemon-support)
    - [FIFO / LIFO Linked List](#fifo--lifo-linked-list)
    - [Ring Buffer](#ring-buffer)
    - [TCP / UNIX Socket Server & Client](#tcp--unix-socket-server--client)
    - [Serial Port (TTY)](#serial-port-tty)
    - [Sub-options Parsing](#sub-options-parsing)
    - [Miscellaneous Utilities](#miscellaneous-utilities)
5. [Data Structures](#data-structures)
6. [Examples](#examples)
7. [Internationalization (i18n)](#internationalization-i18n)
8. [Thread Safety](#thread-safety)

---

## Features

* **Command-Line & Suboption Parser (`parseargs.c`)**:
  * Wrapper around `getopt_long` supporting short-only, long-only, optional, and repeatable 
    (`MULT_PAR`) arguments.
  * Built-in type conversion and validation (`arg_int`, `arg_longlong`, `arg_float`, `arg_double`, 
    `arg_string`, `arg_none`, `arg_function`).
  * Suboption parsing (`sl_get_suboption()`) for key-value lists 
    (e.g., `--camera="width=1920,height=1080,autoexp"`).
  * Automatic sorted `--help` generation with customizable header (`sl_helpstring()`).
* **Configuration Files (`config.c`)**:
  * Reads `key = value` configuration files using the same `sl_option_t` structures as CLI arguments
    (`sl_conf_readopts()`).
  * Supports `#` comments, whitespace trimming, quote stripping (`sl_remove_quotes()`), and dumping
    active options back to text (`sl_print_opts()`).
* **Thread-Safe Ring Buffer (`ringbuffer.c`)**:
  * Mutex-protected circular buffer (`sl_ringbuffer_t`) for both text lines (`sl_RB_readline()`,
    `sl_RB_writestr()`) and binary framing (`sl_RB_write()`, `sl_RB_read()`, `sl_RB_readto()`, 
    `sl_RB_putbyte()`, `sl_RB_hasbyte()`).
* **Sockets & Built-in HTTP/TCP Server (`socket.c`)**:
  * Unified API for IPv4 TCP (`SOCKT_NET`, `SOCKT_NETLOCAL`) and filesystem/abstract UNIX domain
    sockets (`SOCKT_UNIX`, `@name` or `\0name`).
  * Multi-client `poll()`-based server thread (`sl_sock_run_server()`) with 
    `POLLIN | POLLRDHUP | POLLERR | POLLHUP` lifecycle tracking, connection/disconnection callbacks,
    client limits (`SL_DEF_MAXCLIENTS`), and broadcast (`sl_sock_sendall()`).
  * Built-in key-value dispatcher (`sl_sock_hitem_t`) supporting raw TCP commands, indexed keys
    (`key0`, `key[1]`, `key(2)`, `key{3}`), typed variables with modification timestamps
    (`sl_sock_int_t`, `sl_sock_double_t`, `sl_sock_string_t`), and HTTP `GET`/`POST` query parsing.
* **Serial Port I/O (`term2.c`)**:
  * Non-canonical serial communication via Linux `termios2` (`TCGETS2`/`TCSETS2`) supporting 
    arbitrary baudrates (`BOTHER`), custom frame formats (`5..8` data bits, `N/E/O/1/0` parity,
    `1/2` stop bits via `sl_tty_setformat()`), configurable `select()` timeouts (`sl_tty_tmout()`),
    and disconnect detection.
* **Daemonization & Process Control (`daemon.c`)**:
  * Single-instance enforcement via PID files and `/proc` scanning (`sl_check4running()`) with an
    overridable weak handler (`sl_iffound_deflt()`).
  * Standard (`sl_daemonize()`) and forking (`sl_daemonize_fork()`) daemon helpers.
* **Logging & System Utilities (`usefull_macros.c`, `fifo_lifo.c`, `sorting.c`)**:
  * File logging with `flock()` synchronization, log levels (`LOGLEVEL_NONE` .. `LOGLEVEL_ANY`),
    timestamps, and convenience macros (`OPENLOG`, `LOGERR`, `LOGWARN`, `LOGMSG`, `LOGDBG`, `LOG*ADD`).
  * Memory-mapped file wrapper (`sl_mmap()`, `sl_munmap()`), safe numeric string parsers 
    (`sl_str2i()`, `sl_str2ll()`, `sl_str2d()`), non-blocking descriptor polling
    (`sl_canread()`, `sl_canwrite()`), non-echo console input 
    (`sl_setup_con()`, `sl_read_con()`, `sl_getchar()`), colored TTY output 
    (`red()`, `green()`, `WARN()`, `ERR()`), FIFO/LIFO linked lists, and `qsort` comparators.


All public identifiers are prefixed with `sl_` (for "snippets library") to avoid naming collisions.

---

## Building & Installation

### Requirements
* C compiler with GNU C extensions (`gcc` or `clang`)
* CMake >= 4.0
* POSIX Threads (`pthread`) and math library (`libm`)
* `gettext` (optional, disable with `-DNOGETTEXT=ON`)

### Building from source

```bash
git clone --depth=1 https://github.com/eddyem/snippets_library.git
cd snippets_library
mkdir build && cd build
cmake ..
make -j$(nproc)
su -c "make install"
```

The build produces a shared library `libusefull_macros.so` and a pkg-config file.

### CMake options

| Option | Default | Description |
| :--- | :---: | :--- |
| `-DEXAMPLES=ON` | `OFF` | Build all example executables in `examples/` |
| `-DDEBUG=ON` | `OFF` | Enable `Debug` build (`-Wall -Wextra -Werror`, `DBG()` output, `.po`/`.mo` generation) |
| `-DNOGETTEXT=ON` | `OFF` | Disable `gettext` localization support |
| `-DLOCALEDIR=/path` | `<prefix>/share/locale` | Custom directory for compiled translation files |


Example:

```bash
cmake .. -DDEBUG=on -DEXAMPLES=on
```

### Linking

A pkg-config file is installed:

```bash
pkg-config --cflags --libs usefull_macros
```

Or manually:

```bash
gcc -o myapp myapp.c -I/usr/local/include -L/usr/local/lib -lusefull_macros -lm -lpthread
```

---

## Quick Start

```c
#include <usefull_macros.h>

int main(int argc, char **argv) {
    sl_init();                          // locale, gettext, colored output
    green("Hello, world!\n");           // green text on tty
    red("An error occurred\n");         // red text on tty
    return 0;
}
```

Compile:

```bash
gcc -o hello hello.c $(pkg-config --cflags --libs usefull_macros)
```

---

## Module Reference

### Initialization & Locale

```c
void sl_init(void);
```

Must be called once at the beginning of `main()`. It:

- Detects whether `stdout`/`stderr` are terminals and sets up colored output functions accordingly.
- Calls `setlocale(LC_ALL, "")` and `setlocale(LC_NUMERIC, "C")` (decimal point is always a dot).
- If compiled with `GETTEXT` defined, binds the message domain.

**Important:** `sl_init()` must be called before any other library function that generates output.

---

### Colored Terminal Output

When output is a terminal (not redirected to a file or pipe), text can be printed in color:

```c
extern int (*red)(const char *fmt, ...);
extern int (*green)(const char *fmt, ...);
```

These function pointers are set by `sl_init()`. Use them like `printf`:

```c
red("Error code: %d\n", err);
green("Operation successful\n");
```

When output is not a tty, `red` wraps the message between lines of asterisks, and `green` falls
back to plain `printf`.

---

### Error & Warning Macros

```c
#define ERR(...)   // print errno + message, then exit(1)
#define ERRX(...)  // print message (no errno), then exit(1)
#define WARN(...)  // print errno + message, continue
#define WARNX(...) // print message (no errno), continue
```

These use the `_WARN` function pointer (respects colored output). They automatically include the
current `errno` value when using `ERR`/`WARN`.

**Debug macros** (active only when `-DEBUG` is defined):

```c
FNAME()  // print current function name, file, line
DBG(...) // printf-like debug message
```

---

### Memory Management

```c
void *sl_alloc(size_t N, size_t S);
```

Safe `calloc` wrapper. Exits with error message if allocation fails.

Convenience macros:

```c
ALLOC(type, var, size)  // declare + allocate: type *var = calloc(size, sizeof(type))
MALLOC(type, size)      // allocate without declaration
FREE(ptr)               // free and set to NULL
```

**Memory-mapped files:**

```c
typedef struct { char *data; size_t len; } sl_mmapbuf_t;
sl_mmapbuf_t *sl_mmap(const char *filename);
void sl_munmap(sl_mmapbuf_t **b);
```

Maps a file read-only into memory; `sl_munmap` unmaps and frees the structure.

**System memory query:**

```c
uint64_t sl_mem_avail(void);  // available physical memory in bytes
```

---

### String Utilities

```c
char *sl_omitspaces(const char *str);   // skip leading whitespace
char *sl_omitspacesr(const char *str);  // pointer to (last non-space char + 1)
int sl_remove_quotes(char *string);     // remove outer matching quotes (' or ")
int sl_get_keyval(const char *pair, char key[32], char value[128]); // parse "key = value"
```

`sl_remove_quotes` strips matched pairs of single or double quotes from both ends. Returns the
number of pairs removed (0 if none).

`sl_get_keyval` parses a line into key and value:
- Returns `0` if the line is empty or a comment (starts with `#`).
- Returns `1` if only a key is present.
- Returns `2` if both key and value are found.
- Ignores inline `#` comments, strips surrounding whitespace and quotes.

---

### Number Conversion

```c
int sl_str2i(int *num, const char *str);
int sl_str2ll(long long *num, const char *str);
int sl_str2d(double *num, const char *str);
```

Strict `strtoll`/`strtod` wrappers that reject empty strings, trailing garbage characters, and
integer/floating-point overflows (`ERANGE`, `INT_MIN`..`INT_MAX`). Return `TRUE` (`1`) on success,
`FALSE` (`0`) on failure. The output pointer num may be `NULL` to validate syntax only.

---

### Console / Terminal I/O

For non-canonical, no-echo terminal input:

```c
void sl_setup_con(void);     // switch terminal to raw mode
void sl_restore_con(void);   // restore original terminal settings
int sl_read_con(void);       // non-blocking read (0 if no key)
int sl_getchar(void);        // blocking read of one character
```

Typical usage:

```c
sl_setup_con();
int ch = sl_getchar();
sl_restore_con();
```

**Important:** these functions modify a static global `struct termios2` and are **not thread-safe**.

---

### Logging

```c
typedef enum {
    LOGLEVEL_NONE,   // no logging
    LOGLEVEL_ERR,    // only errors
    LOGLEVEL_WARN,   // warnings + errors
    LOGLEVEL_MSG,    // all except debug
    LOGLEVEL_DBG,    // all messages
    LOGLEVEL_ANY     // everything
} sl_loglevel_e;

sl_log_t *sl_createlog(const char *logpath, sl_loglevel_e level, int prefix);
void sl_deletelog(sl_log_t **log);
int sl_putlogt(int timest, sl_log_t *log, sl_loglevel_e lvl, const char *fmt, ...);
```

If `prefix `is non-zero, each entry is prefixed with a level tag (e.g. `[ERR]`).

A "global" log is managed through `sl_globlog`:

```c
extern sl_log_t *sl_globlog;
```

Convenience macros (write to `sl_globlog`):

| Macro | Meaning |
|-------|---------|
| `OPENLOG(path, level, prefix)` | Open global log |
| `LOGERR(...)` / `LOGERRADD(...)` | Error with / without timestamp |
| `LOGWARN(...)` / `LOGWARNADD(...)` | Warning with / without timestamp |
| `LOGMSG(...)` / `LOGMSGADD(...)` | Message with / without timestamp |
| `LOGDBG(...)` / `LOGDBGADD(...)` | Debug with / without timestamp |

Timestamps use format `YYYY/MM/DD-HH:MM:SS`. Each write locks the file descriptor via
`flock(LOCK_EX)` to prevent interleaved lines across threads or processes.

---

### Command-line Argument Parsing

Built on top of `getopt_long`. Supports:

- Short-only, long-only, and combined options.
- No-argument (`NO_ARGS`), required-argument (`NEED_ARG`), optional-argument (`OPT_ARG`), 
    and repeatable (`MULT_PAR`) flags.
- Built-in types: `arg_none`, `arg_int`, `arg_longlong`, `arg_double`, `arg_float`, `arg_string`,
    and `arg_function`.
- Automatic alphabetically sorted `--help` generation.

**Option descriptor:**

```c
typedef struct {
    const char *name;       // long option (NULL for short-only)
    sl_hasarg_e has_arg;    // NO_ARGS, NEED_ARG, OPT_ARG, or MULT_PAR
    int *flag;              // NULL - return val; else set *flag = val
    int val;                // short option character or flag value
    sl_argtype_e type;      // arg_int, arg_longlong, arg_double, arg_float,
                            // arg_string, arg_function
    void *argptr;           // pointer to variable or callback function
    const char *help;       // help text (mandatory; end_option marks end)
} sl_option_t;
```

**Helper macros:**

```c
#define APTR(x) ((void*)x)
#define end_option {0, 0, 0, 0, 0, 0, 0} 
```

**Functions:**

```c
void sl_parseargs(int *argc, char ***argv, sl_option_t *options);
void sl_parseargs_hf(int *argc, char ***argv, sl_option_t *options,
                     void (*helpfun)(int, sl_option_t*));
void sl_showhelp(int oindex, sl_option_t *options);
void sl_helpstring(char *s);  // customize help header
```

After `sl_parseargs()` returns, `*argc` and `*argv` are shifted to point to remaining positional
(non-option) arguments.

**Multi-parameters** (`MULT_PAR`): options that may appear multiple times. The library allocates a
`NULL`-terminated array of pointers, each pointing to a newly allocated value. For `arg_string`,
each element is a pointer to a `strdup`'d string; for numeric types, each is a pointer to a
heap-allocated number.

**Function callback** (`arg_function`): the callback must have signature `int (*fn)(void *arg)` and
receives a `strdup`'d argument string. Should return `TRUE` on success or `FALSE` to trigger 
help/error handling.

**Custom help function:** pass a function pointer to `sl_parseargs_hf` to handle errors differently
than the default `sl_showhelp` (which calls `exit(-1)`).

**Example:**

```c
int verbose = 0;
char *output = NULL;
sl_option_t opts[] = {
    {"verbose", NO_ARGS,  NULL, 'v', arg_none,   APTR(&verbose), "increase verbosity"},
    {"output",  NEED_ARG, NULL, 'o', arg_string, APTR(&output),  "output file"},
    end_option
};

int main(int argc, char **argv) {
    sl_init();
    sl_parseargs(&argc, &argv, opts);
    // argc, argv now contain non-option arguments
}
```

---

### Configuration Files

Reads `key = value` pairs from a configuration file and feeds them through the same `sl_option_t` table
used for CLI arguments:

```c
int sl_conf_readopts(const char *filename, sl_option_t *options);
char *sl_print_opts(sl_option_t *opt, int showall);
void sl_conf_showhelp(int idx, sl_option_t *options);
```

`sl_conf_readopts` reads a file with lines like:

```
# comment
key1 = value1
key2
key3 = "quoted value"
```

Each non-comment line is converted to `--key=value` (or `--key` if no value) and passed to
`sl_parseargs`. Returns the number of recognized options.

`sl_print_opts` generates a string representation of current option values (useful for debugging or
saving state). The returned string must be freed with `free()`.

Example configuration file:
```ini
Server settings
port = 8080
local
logfile = "/var/log/myapp.log"
```


---

### Daemon Support

```c
int sl_daemonize();
int sl_daemonize_fork();
void sl_check4running(char *selfname, char *pidfilename);
char *sl_getPSname(pid_t pid);
void sl_iffound_deflt(pid_t pid);  // WEAK - overridable
```

`sl_daemonize()`:
- `setsid()`;
- `chdir("/")`;
- `umask(0)`;
- closes stdin/stdout/stderr, reopens to `/dev/null`;
- ignores `SIGHUP`;
- returns 0 on success, -1 on failure.

`sl_daemonize_fork()`:
- `fork()` and kill master process;
- run `sl_daemonize()`.

`sl_check4running()`:
- Checks a PID file and `/proc` for a running process with the same name.
- If found, calls `sl_iffound_deflt(pid)` (by default prints a message and exits).
- Otherwise writes its own PID to `pidfilename`.

Override `sl_iffound_deflt` in your application (it is `__attribute__((weak))`):

```c
void sl_iffound_deflt(pid_t pid) {
    fprintf(stderr, "Already running (pid %d)\n", pid);
    exit(1);
}
```

---

### FIFO / LIFO Linked List

A simple singly-linked list with both head and tail pointers.

```c
typedef struct sl_buff_node {
    void *data;
    struct sl_buff_node *next, *last;
} sl_list_t;

sl_list_t *sl_list_push(sl_list_t **lst, void *v);       // LIFO (push to head)
sl_list_t *sl_list_push_tail(sl_list_t **lst, void *v);  // FIFO (push to tail)
void *sl_list_pop(sl_list_t **lst);                      // pop from head
```

`sl_list_pop` returns the data pointer and frees the node. The caller is responsible for freeing
the data if needed.

---

### Ring Buffer

A thread-safe, fixed-size ring buffer for byte streams, protected by `pthread_mutex_t`.

```c
typedef struct {
    uint8_t *data;
    size_t length, head, tail;
    pthread_mutex_t busy;
} sl_ringbuffer_t;

sl_ringbuffer_t *sl_RB_new(size_t size);
void sl_RB_delete(sl_ringbuffer_t **b);
size_t sl_RB_read(sl_ringbuffer_t *b, uint8_t *s, size_t len);
ssize_t sl_RB_readto(sl_ringbuffer_t *b, uint8_t byte, uint8_t *s, size_t len);
ssize_t sl_RB_readline(sl_ringbuffer_t *b, char *s, size_t len);
int sl_RB_putbyte(sl_ringbuffer_t *b, uint8_t byte);
size_t sl_RB_write(sl_ringbuffer_t *b, const uint8_t *str, size_t len);
size_t sl_RB_writestr(sl_ringbuffer_t *b, char *s);
size_t sl_RB_datalen(sl_ringbuffer_t *b);
size_t sl_RB_freesize(sl_ringbuffer_t *b);
void sl_RB_clearbuf(sl_ringbuffer_t *b);
ssize_t sl_RB_hasbyte(sl_ringbuffer_t *b, uint8_t byte);
```

Key behaviors:

- `sl_RB_readline()` reads up to and including a newline (`\n`), replaces `\n` with `\0`.
- `sl_RB_readto()` reads until (and including) a specified byte.
- `sl_RB_writestr()` ensures the string ends with `\n` before writing.
- `sl_RB_hasbyte()` returns the byte offset of `byte` from `head`, or `-1` if not found
- All read/write operations are atomic with respect to the mutex.

---

### TCP / UNIX Socket Server & Client

A high-level IPv4 TCP (`AF_INET`) and UNIX domain socket framework with automatic key-value command
dispatching and built-in HTTP `GET`/`POST` support.

**Socket types:**

```c
typedef enum { SOCKT_UNIX, SOCKT_NETLOCAL, SOCKT_NET } sl_socktype_e;
```

Defines UNIX-socket, local INET socket (listens for `127.0.0.1:port`) and common INET socket (listens 
for `0.0.0.0:port`). IPv6 is prohibited.

**Creating and destroying:**

```c
sl_sock_t *sl_sock_run_server(sl_socktype_e type, const char *path,
                              int bufsiz, sl_sock_hitem_t *handlers);
sl_sock_t *sl_sock_run_client(sl_socktype_e type, const char *path, int bufsiz);
void sl_sock_delete(sl_sock_t **sock);
```

- `path` for UNIX sockets: file path; prefix with `\0` or `@` for abstract namespace.
- `path` for INET sockets: `"host:port"` (client/server), `"port"` or `":port"` (server).
- `handlers`: `NULL`-terminated array of key-value handlers (see below).
- `bufsiz`: internal ring buffer size (`<= 0` selects default).

**Sending data:**

```c
ssize_t sl_sock_sendbinmessage(sl_sock_t *socket, const uint8_t *msg, size_t l);
ssize_t sl_sock_sendstrmessage(sl_sock_t *socket, const char *msg);
ssize_t sl_sock_sendbyte(sl_sock_t *socket, uint8_t byte);
int sl_sock_sendall(sl_sock_t *sock, const uint8_t *data, size_t len); // server only
```

**Reading (client):**

```c
ssize_t sl_sock_readline(sl_sock_t *sock, char *str, size_t len);
```

**Handler dispatch (server):**

```c
typedef sl_sock_hresult_e (*sl_sock_msghandler)(struct sl_sock *s,
                            struct sl_sock_hitem *item, const char *val);

typedef struct sl_sock_hitem {
    sl_sock_msghandler handler;
    const char *key;
    const char *help;
    void *data;              // user data (e.g., &variable)
} sl_sock_hitem_t;
```



Field `help` allows you to show help message for `key` when user sends "help" message, format:
"key: help". All items shown are strictly in user's order.

Field and `key` could be NULL, in this case "help" for this item will just send string in `help`.
The `handler` in this case should be inited with `sl_comment`.

Field `data` is for internal user's usage or for key numbering (see later).
End of list is `handler == NULL`.

Handler results:

```c
typedef enum {
    RESULT_OK, RESULT_FAIL, RESULT_BADVAL,
    RESULT_BADKEY, RESULT_SILENCE
} sl_sock_hresult_e;
```

Built-in handlers for common types:

```c
sl_sock_hresult_e sl_sock_inthandler(...);  // int64_t
sl_sock_hresult_e sl_sock_dblhandler(...);  // double
sl_sock_hresult_e sl_sock_strhandler(...);  // string
```

**Optional key numbering** (`key[0]`, `key(1)`, `key{2}`, `key3`):

In this case you should init field `data` in `sl_sock_hitem_t` with pointer to `sl_sock_keyno_t`.
Then the appropriate handler called with `sl_sock_keyno_t->n` inited with this number.

```c
typedef struct { double magick; int n; } sl_sock_keyno_t;
#define SL_SOCK_KEYNO_DEFAULT { .magick = -INFINITY, .n = -1 }
void sl_sock_keyno_init(sl_sock_keyno_t *k);
int sl_sock_keyno_check(sl_sock_keyno_t *k);
```

**Server hooks:**

```c
void sl_sock_changemaxclients(sl_sock_t *sock, int val);
void sl_sock_maxclhandler(sl_sock_t *sock, void (*h)(int));
void sl_sock_connhandler(sl_sock_t *sock, int (*h)(struct sl_sock*));
void sl_sock_dischandler(sl_sock_t *sock, void (*h)(struct sl_sock*));
void sl_sock_defmsghandler(sl_sock_t *sock, sl_sock_hresult_e (*h)(struct sl_sock*, const char*));
```

The server thread automatically handles `POLLIN` events, parses messages using `sl_get_keyval`, and
dispatches them to matching handlers. HTTP `GET`/`POST` requests are partially parsed: `GET`
parameters are URL-decoded and dispatched; `POST` data is accumulated and then parsed.

---

### Serial Port (TTY)

Non-canonical serial port I/O using Linux termios2 (`TCGETS2`/`TCSETS2`) to support arbitrary
non-standard baudrates (`BOTHER`):

```c
typedef struct {
    char *portname;
    int speed;
    char *format;     // e.g., "8N1"
    int comfd;
    char *buf;
    size_t bufsz, buflen;
    int exclusive;
} sl_tty_t;

int sl_tty_fdescr(const char *comdev, const char *format, int speed, int exclusive);
sl_tty_t *sl_tty_new(char *comdev, int speed, size_t bufsz);
int sl_tty_setformat(sl_tty_t *d, const char *format);
sl_tty_t *sl_tty_open(sl_tty_t *d, int exclusive);
int sl_tty_read(sl_tty_t *d);
int sl_tty_write(int comfd, const char *buff, size_t length);
void sl_tty_close(sl_tty_t **descr);
int sl_tty_tmout(sl_tty_t *d, double usec);
```

Format string: three characters - data bits (5-8), parity (N/E/O/0/1), stop bits (1/2). Example:
`"8N1"`.

Uses `struct termios2` via `ioctl(TCGETS2/TCSETS2)` to support arbitrary baud rates (not limited to
the standard `Bxxx` constants).

`sl_tty_read` uses `select()` with a configurable timeout (default 5 ms, change with
`sl_tty_tmout`). Returns the number of bytes read; data is placed in `d->buf` with length
`d->buflen`.

`sl_tty_fdescr` allows to use library functions for opening serial device with given path, format string,
non-standard speed, marking it as exclusive (not share with other processes) or not. It doesn't allocates
memory and just returns opened tty file descriptor or `-1` in case of error.


---

### Sub-options Parsing

Parses strings like `key1=val1:key2=val2,key3`:

```c
typedef struct {
    const char *name;
    sl_hasarg_e has_arg;
    sl_argtype_e type;
    void *argptr;
} sl_suboption_t;

int sl_get_suboption(char *str, sl_suboption_t *opt);
```

The input string is tokenized on `:` and `,`; each token is matched against option names
(case-insensitive).

---

### Miscellaneous Utilities

```c
const char *sl_libversion(void);    // returns PACKAGE_VERSION string
double sl_dtime(void);              // UNIX time as double (seconds)
long sl_random_seed(void);          // seed from /dev/random or time
int sl_canread(int fd);             // non-blocking select() for read
int sl_canwrite(int fd);            // non-blocking select() for write
```

### Sorting helpers

With `qsort()` you can use these functions:

- `sl_cmpchar` - sort array of chars;
- `sl_cmpint` - sort array of integers;
- `sl_cmpdouble` - sort array of doubles;
- `sl_cmpstring` - sort array of `char*`.

---

## Data Structures

| Structure | Purpose |
|-----------|---------|
| `sl_option_t` | Command-line option descriptor |
| `sl_suboption_t` | Sub-option descriptor |
| `sl_tty_t` | Serial port state |
| `sl_log_t` | Log file descriptor |
| `sl_mmapbuf_t` | Memory-mapped file |
| `sl_list_t` | Linked list node |
| `sl_ringbuffer_t` | Thread-safe ring buffer |
| `sl_sock_t` | Socket state (client or server) |
| `sl_sock_hitem_t` | Socket handler item |
| `sl_sock_int_t` | Timestamped `int64_t` |
| `sl_sock_double_t` | Timestamped `double` |
| `sl_sock_string_t` | Timestamped string |
| `sl_sock_keyno_t` | Optional key number |

---

## Examples

When built with `-DEXAMPLES=ON`, the following executables are produced in `build/examples/`:

| Example | Source File(s) | Description |
| :--- | :--- | :--- |
| `helloworld` | `helloworld.c` | Non-canonical, no-echo single-key console input (`sl_setup_con`, `sl_getchar`). |
| `options` | `options.c`, `cmdlnopts.c` | Full CLI parsing (`MULT_PAR`, long/short-only opts), PID-file locking, logging, and interactive serial terminal. |
| `suboptions` | `suboptions.c` | Compound `--key=k1=v1,k2=v2` parsing (`sl_get_suboption`) and custom `arg_function` callbacks. |
| `conffile` | `conffile.c`, `confexample.conf` | Reading configuration files into `sl_option_t` arrays (`sl_conf_readopts`) and formatting option dumps (`sl_print_opts`). |
| `fifo` | `fifo.c` | Stack (LIFO via `sl_list_push`) and queue (FIFO via `sl_list_push_tail`) operations. |
| `ringbuffer` | `ringbuffer.c` | Interactive line-buffered text ring buffer (`sl_RB_writestr`, `sl_RB_readline`). |
| `rb_binary` | `rb_binary.c` | Multi-threaded Producer–Consumer binary framing with delimiter extraction (`sl_RB_write`, `sl_RB_putbyte`, `sl_RB_readto`). |
| `mmap_files` | `mmap_files.c` | Memory-mapped file inspection (`sl_mmap`), strict number parsing (`sl_str2ll`, `sl_str2d`), `qsort` comparators (`sl_cmpint`, `sl_cmpdouble`), and `sl_canread` timeout check. |
| `serial` | `serial.c` | Serial port reader supporting custom baudrates, frame formats (`8N1`, `7E2`, `8O1`), read timeouts, and disconnect detection. |
| `daemon` | `daemon.c` | Daemonization (`sl_daemonize`), duplicate process check (`sl_check4running`), and child process supervision. |
| `sort` | `sort.c` | Command-line string sorting using `sl_cmpstring`. |
| `clientserver` | `clientserver.c` | Interactive TCP/UNIX client and multi-client server with key-number handlers (`flags[bit]`) and broadcast (`sl_sock_sendall`). |
| `httpserver` | `httpserver.c` | HTTP `GET`/`POST` and raw TCP server exposing timestamped parameters and indexed channels. |


### Quick Test: `httpserver`
```bash
./examples/httpserver -p 12345 -L
```
In another terminal:
```bash
curl "http://127.0.0.1:12345/help"
curl -4 "http://localhost:4546/counter=42&gain=2.75&label=test+run&ch[2]=4.2"
curl -4 "http://localhost:4546/status"
curl -4 -X POST -d "counter=100&ch=1.1" "http://localhost:4546/"

```

---

## Internationalization (i18n)

If compiled with `GETTEXT` defined, the `_()` macro wraps `gettext()`. Translation files are
expected in the `locale/` directory. The library generates `.po` and `.mo` files during the build
(in Debug mode). To disable, define `NOGETTEXT`.

```c
#define _(String)  gettext(String)    // when GETTEXT is defined
#define _(String)  (String)           // otherwise
```

---

## Thread Safety

- **Ring buffer:** all operations are protected by a `pthread_mutex_t`.
- **Logging:** file writes are guarded with `flock(LOCK_EX)`.
- **Sockets:** server thread uses `poll()`; client read thread is separate; send operations lock
    the socket mutex.
- **Console I/O:** `sl_setup_con`/`sl_read_con`/`sl_getchar`/`sl_restore_con` are **not** 
    thread-safe (global terminal state).

---

