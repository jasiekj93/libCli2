# libcli2

A lightweight, **heap-free** interactive command-line interface library for embedded C++17 systems.

libcli2 gives any microcontroller with a UART (or similar byte stream) a fully-featured interactive shell: command history, tab completion, ANSI colour / cursor control, Unix-style pipes, a rich set of built-in filesystem programs, and a clean plugin API for custom commands — all with **zero dynamic memory allocation**.

---

## Table of Contents

1. [Features](#features)
2. [Quick Start](#quick-start)
3. [Architecture Overview](#architecture-overview)
   - [Data Flow](#data-flow)
   - [Key Components](#key-components)
4. [Terminal Interface](#terminal-interface)
   - [Lifecycle](#lifecycle)
   - [processChar](#processchar)
   - [printLog — Non-destructive Logging](#printlog--non-destructive-logging)
   - [Raw-Key Mode](#raw-key-mode)
5. [Built-in Programs](#built-in-programs)
   - [File & Directory Management](#file--directory-management)
   - [Text Processing](#text-processing)
   - [Filesystem Control](#filesystem-control)
   - [Utilities](#utilities)
6. [Piping](#piping)
7. [Getopt — Option Parsing](#getopt--option-parsing)
8. [Filesystem Backend](#filesystem-backend)
   - [System Interface](#system-interface)
   - [File Interface](#file-interface)
   - [Directory Interface](#directory-interface)
   - [POSIX Example](#posix-example)
9. [Writing a Custom Program](#writing-a-custom-program)
   - [Minimal Program](#minimal-program)
   - [Using Options (Getopt)](#using-options-getopt)
   - [Reading stdin](#reading-stdin)
   - [Using the Filesystem](#using-the-filesystem)
   - [Full-Screen / Raw-Key Programs](#full-screen--raw-key-programs)
10. [Configuration Reference](#configuration-reference)
11. [Building](#building)
12. [Running the Tests](#running-the-tests)
13. [Dependencies](#dependencies)
14. [License](#license)

---

## Features

| Feature | Details |
|---|---|
| **Heap-free** | Uses [ETL](https://www.etlcpp.com/) containers exclusively — `new`/`delete` are never called |
| **ANSI/VT-100** | Colour, cursor movement, bold/dim, erase-to-end-of-line |
| **Command history** | Configurable ring buffer, navigable with ↑ / ↓ |
| **Tab completion** | Completes program names and filesystem paths |
| **Piping** | `cmd1 | cmd2 | cmd3` — up to `MAX_PIPE_STAGES` stages |
| **Abstract I/O** | Any `OutputStream` / `InputStream` (UART, USB-CDC, sockets, …) |
| **Abstract filesystem** | Plug in FAT, LittleFS, SPIFFS, POSIX or any custom backend |
| **printLog** | Inject log lines at any time without corrupting the prompt |
| **Full-screen programs** | Raw-key mode enables editors like `ed` and `hexed` |
| **Easy to extend** | A single `run()` override is all that a new program needs |
| **C++17** | No `<iostream>`, no `<string>`, no standard-library heap |

---

## Quick Start

### 1 — Implement `OutputStream`

```cpp
#include <libcli2/OutputStream.hpp>

class UartOutputStream : public cli2::OutputStream
{
public:
    void putChar(char c) override
    {
        uart_send_byte(static_cast<uint8_t>(c));
    }
};
```

### 2 — Implement `filesystem::System` (optional)

Skip this step if you do not need filesystem programs (`ls`, `cat`, `cp`, …).
See the [Filesystem Backend](#filesystem-backend) section for the full interface.

### 3 — Create the terminal and register programs

```cpp
#include <libcli2/Factory.hpp>
#include <libcli2/Programs.hpp>   // all built-in headers

UartOutputStream  out;
MyFilesystem      fs;   // your filesystem::System subclass

auto terminal = cli2::Factory::createTerminal(out);
terminal->setFilesystem(fs);   // omit if no filesystem
terminal->setPrompt("cli2$ ");

// Register whichever built-ins you need
cli2::programs::Ls     ls;
cli2::programs::Cat    cat;
cli2::programs::Cp     cp;
cli2::programs::Mv     mv;
cli2::programs::Rm     rm;
cli2::programs::Mkdir  mkdir;
cli2::programs::Touch  touch;
cli2::programs::Wc     wc;
cli2::programs::Crc32  crc32;

terminal->addProgram(ls);
terminal->addProgram(cat);
terminal->addProgram(cp);
terminal->addProgram(mv);
terminal->addProgram(rm);
terminal->addProgram(mkdir);
terminal->addProgram(touch);
terminal->addProgram(wc);
terminal->addProgram(crc32);

terminal->start();   // prints banner + first prompt
```

### 4 — Feed received bytes in your main loop

```cpp
while (true)
{
    if (uart_data_available())
        terminal->processChar(uart_read_byte());
}
```

That is all that is required to have a working interactive shell.

---

## Architecture Overview

### Data Flow

```
  UART RX byte
       │
       ▼
 Terminal::processChar(c)
       │
       ├──► AnsiParser          decodes VT-100 escape sequences into Key structs
       │
       ├──► LineEditor          manages the editable input buffer, cursor,
       │        │               history recall, tab completion
       │        └──► OutputStream  echo characters back to the terminal
       │
       └──(Enter pressed)───────────────────────────────────────────────────┐
                                                                             │
                                                                             ▼
                                                                     CommandParser
                                                                (tokenise, split pipes)
                                                                             │
                                                             ┌───────────────┴───────────────┐
                                                             │  Stage 0  …  Stage N          │
                                                             │  Program::run()               │
                                                             │    ProgramContext {            │
                                                             │      input  (PipeBuffer|null)  │
                                                             │      output (PipeBuffer|term)  │
                                                             │      error  (terminal)         │
                                                             │    }                           │
                                                             └───────────────────────────────┘
```

### Key Components

| Component | File | Responsibility |
|---|---|---|
| `Terminal` | `libcli2/Terminal.hpp` | Abstract interface; entry point for the application |
| `TerminalImpl` | `libcli2/internal/TerminalImpl.hpp` | Concrete implementation (created by `Factory`) |
| `Factory` | `libcli2/Factory.hpp` | Creates a `Terminal` instance |
| `LineEditor` | `libcli2/internal/LineEditor.hpp` | Editable input line, cursor movement, history |
| `AnsiParser` | `libcli2/internal/AnsiParser.hpp` | VT-100 / ANSI escape sequence decoder |
| `History` | `libcli2/internal/History.hpp` | Circular command history buffer |
| `CommandParser` | `libcli2/internal/CommandParser.hpp` | Tokenises input; splits on `\|` for pipes |
| `PipeBuffer` | `libcli2/internal/PipeBuffer.hpp` | Fixed-size ring buffer connecting pipe stages |
| `Getopt` | `libcli2/Getopt.hpp` | POSIX-style option parser for programs |
| `Program` | `libcli2/Program.hpp` | Abstract base class for every command |
| `filesystem::System` | `libcli2/filesystem/System.hpp` | Abstract filesystem interface |
| `filesystem::File` | `libcli2/filesystem/File.hpp` | Abstract file handle |
| `filesystem::Directory` | `libcli2/filesystem/Directory.hpp` | Abstract directory handle |

---

## Terminal Interface

### Lifecycle

```
Factory::createTerminal(out)
          │
          ├── setFilesystem(fs)     optional
          ├── setPrompt("cli2$ ")   optional
          ├── addProgram(prog)      repeat for each program
          │
          └── start()              prints banner, first prompt
                   │
                   └── (loop) processChar(c)
```

### processChar

```cpp
void processChar(char c);
```

Feed every byte received from the host into this function.  The terminal handles:

- **Printable characters** — inserted at the cursor position in the line buffer.
- **Backspace / Delete** — removes the character to the left of the cursor.
- **Arrow keys** — ← / → move the cursor; ↑ / ↓ navigate history.
- **Home / End** — jump to start or end of the line.
- **Tab** — trigger completion for program names and paths.
- **Enter / CR** — parse and execute the current line.
- **Ctrl-C** — abort the current line.
- **Ctrl-L** — clear screen, reprint prompt.
- **ESC sequences** — decoded transparently by `AnsiParser`.

### printLog — Non-destructive Logging

```cpp
void printLog(etl::string_view message);
```

Designed for multi-tasking environments where a background task (FreeRTOS, baremetal ISR, …) needs to print a log line while the user is typing.

**What it does:**
1. Sends a carriage return to move to column 0.
2. Erases the current prompt line (ANSI erase-to-end-of-line).
3. Prints `message` followed by `\r\n`.
4. Reprints the prompt and the partial input the user typed so far, with the cursor in the correct position.

**Example (FreeRTOS task):**

```cpp
void sensorTask(void*)
{
    for (;;)
    {
        float temp = readTemperature();
        if (temp > 80.0f)
        {
            char buf[64];
            snprintf(buf, sizeof(buf), "[WARN] temperature %.1f °C", temp);
            terminal->printLog(buf);
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
```

The shell prompt is never broken; it is restored transparently after every log line.

### Raw-Key Mode

Some programs (`ed`, `hexed`) need to receive individual key-press events rather than complete lines.  They call:

```cpp
terminal->setRawKeyHandler(myHandler, this);
```

While a raw handler is active, `processChar` decodes each key and forwards it directly to the handler — `LineEditor` is bypassed entirely.  When the program exits it calls:

```cpp
terminal->clearRawKeyHandler();
terminal->reprompt();
```

---

## Built-in Programs

Include `<libcli2/Programs.hpp>` to get all built-in headers in one go.

### File & Directory Management

#### `cat` — concatenate and print files

```
cat [file...]
```

Prints each file in order.  With no arguments, reads from standard input (useful in pipes):

```sh
cli2$ cat /etc/config.txt
cli2$ echo hello | cat
hello
cli2$ cat file1.txt file2.txt
```

---

#### `cp` — copy files

```
cp [-r] <source> <dest>
cp [-r] <source>... <directory>
```

Copies `source` to `dest`.  If `dest` already exists as a directory the file is placed inside it.  Multiple sources require `dest` to be a directory.

| Flag | Meaning |
|---|---|
| `-r` | Recursively copy a source directory and its contents |

```sh
cli2$ cp config.txt config.bak
cli2$ cp -r /data /backup/data
cli2$ cp a.txt b.txt c.txt /archive
```

---

#### `du` — disk usage

```
du [path...]
```

Prints the number of allocated filesystem blocks for each path, followed by the path itself.  Recurses into directories.

```sh
cli2$ du /
4       /logs/system.log
12      /data
16      /
```

---

#### `ed` — line-oriented text editor

```
ed [file]
```

A classic line-based editor inspired by POSIX `ed`.  Uses raw-key mode so it receives individual keystrokes.  Suitable for editing small text files over a serial terminal.

---

#### `hexed` — full-screen hex editor

```
hexed <file>
```

Opens a file and displays its contents as a two-column hex + ASCII view.  Navigate with arrow keys; edit individual nibbles in place.  Press `q` to quit, `w` to write changes.

---

#### `hexdump` — hex dump

```
hexdump [-C] [file...]
```

Prints a hex dump of each file.

| Flag | Meaning |
|---|---|
| `-C` | Canonical format: offset, 16 hex bytes, ASCII sidebar |

```sh
cli2$ hexdump -C firmware.bin | cat
00000000  7f 45 4c 46 02 01 01 00  00 00 00 00 00 00 00 00  |.ELF............|
```

---

#### `ls` — list directory contents

```
ls [-l] [-a] [path...]
```

| Flag | Meaning |
|---|---|
| `-l` | Long format: type, size, name |
| `-a` | Show hidden entries (names starting with `.`) |

```sh
cli2$ ls
config.txt    data/    logs/
cli2$ ls -l /data
F   1024  readings.csv
D      0  archive/
cli2$ ls -la /
```

---

#### `mkdir` — create directories

```
mkdir [-p] <dir>...
```

| Flag | Meaning |
|---|---|
| `-p` | Create parent directories as needed; no error if the directory already exists |

```sh
cli2$ mkdir logs
cli2$ mkdir -p /data/2026/march
```

---

#### `mv` — move or rename files

```
mv <source> <dest>
mv <source>... <directory>
```

Renames `source` to `dest` using the filesystem `rename()` call (single operation, no data copy).  When `dest` is an existing directory, sources are moved into it.

```sh
cli2$ mv old_name.txt new_name.txt
cli2$ mv a.txt b.txt c.txt /archive
```

---

#### `rm` — remove files

```
rm [-r] [-f] <path>...
```

| Flag | Meaning |
|---|---|
| `-r` | Remove directories and their contents recursively |
| `-f` | Do not print errors for non-existent files |

```sh
cli2$ rm temp.txt
cli2$ rm -rf /tmp
```

---

#### `rmdir` — remove empty directories

```
rmdir <dir>...
```

Fails if the directory is non-empty.

---

#### `touch` — create or update files

```
touch <file>...
```

Creates the file if it does not exist.  Has no effect on an existing file (timestamps are not supported in the abstract interface).

```sh
cli2$ touch /data/new_session.log
```

---

#### `tree` — directory tree

```
tree [path]
```

Prints a visual tree of the directory hierarchy rooted at `path` (default: current directory).

```sh
cli2$ tree /
/
├── config.txt
├── data/
│   ├── readings.csv
│   └── archive/
└── logs/
    └── system.log
```

---

#### `truncate` — set file size

```
truncate -s <size> <file>...
```

Sets each file to exactly `<size>` bytes.  If the file is shorter it is extended with zero bytes; if longer it is trimmed.

| Option | Meaning |
|---|---|
| `-s <size>` | Target size in bytes (required) |

```sh
cli2$ truncate -s 0 /logs/system.log     # clear a log file
cli2$ truncate -s 4096 /data/alloc.bin   # pre-allocate 4 KiB
```

---

### Text Processing

#### `echo` — print text

```
echo [text...]
```

Joins all arguments with spaces and prints them followed by a newline.

```sh
cli2$ echo Hello, world!
Hello, world!
cli2$ echo firmware version 1.0.0
firmware version 1.0.0
```

---

#### `nl` — number lines

```
nl [-b a] [file...]
```

Adds line numbers to each line of each file.

| Option | Meaning |
|---|---|
| `-b a` | Number all lines, including blank ones (default: skip blank lines) |

```sh
cli2$ nl config.txt
     1  [network]
     2  ip=192.168.1.1
     3
     4  [system]
     5  log_level=warn

cli2$ nl -b a config.txt
     1  [network]
     2  ip=192.168.1.1
     3
     4  [system]
     5  log_level=warn
```

---

#### `wc` — word / line / byte count

```
wc [-l] [-w] [-c] [file...]
```

With no flags all three counts are shown.

| Flag | Meaning |
|---|---|
| `-l` | Count lines only |
| `-w` | Count words only |
| `-c` | Count bytes only |

```sh
cli2$ wc config.txt
  32  128 1024 config.txt
cli2$ wc -l *.log
  450 system.log
  120 error.log
  570 total
```

---

### Filesystem Control

#### `format` — format filesystem

```
format -y
```

Formats the mounted filesystem.  The `-y` confirmation flag is **mandatory** to prevent accidental data loss.

```sh
cli2$ format
format: use -y to confirm
cli2$ format -y
Formatting... done.
```

---

#### `mount` — mount / unmount filesystem

```
mount [-u]
```

| Flag | Meaning |
|---|---|
| _(none)_ | Mount the filesystem |
| `-u` | Unmount the filesystem |

```sh
cli2$ mount
cli2$ mount -u
```

---

### Utilities

#### `crc32` — CRC-32 checksum

```
crc32 <file>...
```

Computes the standard ISO 3309 / ITU-T V.42 CRC-32 (polynomial `0xEDB88320`, reflected) of each file and prints it in the same format as the Linux `crc32` utility:

```
XXXXXXXX  <filename>
```

```sh
cli2$ crc32 firmware.bin
a3f2c81d  firmware.bin
cli2$ crc32 file1.bin file2.bin
deadbeef  file1.bin
cafebabe  file2.bin
```

Useful for verifying firmware or data integrity over a serial link.

---

#### `man` — manual pages

```
man <program>
```

Displays the synopsis and a table of accepted options for any registered program.

```sh
cli2$ man cp
NAME
    cp

SYNOPSIS
    cp [-r] <source> <dest>  |  cp [-r] <source>... <dir>

OPTIONS
    -r    copy directories recursively
```

---

#### `pwd` — print working directory

```
pwd
```

```sh
cli2$ pwd
/data/2026
```

---

## Piping

The shell supports Unix-style pipes.  Up to `MAX_PIPE_STAGES` (default 4) commands can be chained.

```sh
cli2$ cat big_log.txt | wc -l
1024

cli2$ cat config.txt | nl
     1  [network]
     2  ip=192.168.1.1
     ...
```

Internally, a `PipeBuffer` of `PIPE_BUFFER_SIZE` bytes (default 512 B) connects adjacent stages.  The left-hand program writes into the buffer; the right-hand program reads from it.

---

## Getopt — Option Parsing

`cli2::Getopt` is a compact, heap-free implementation of the POSIX `getopt` interface used by all built-in programs:

```cpp
#include <libcli2/Getopt.hpp>

// Option string: 'r' no-arg, 's' requires argument
Getopt opt(args, "rs:");
int c;
while ((c = opt.next()) != -1)
{
    switch (c)
    {
    case 'r': recursive = true;       break;
    case 's': size = opt.getOptarg(); break;
    case '?': /* unknown option */    break;
    }
}
// Non-option arguments start at args[opt.optind()]
```

`getOptarg()` returns an `etl::string_view` pointing into the original argument — no copies are made.

---

## Filesystem Backend

### System Interface

Derive from `cli2::filesystem::System` and implement all pure-virtual methods:

```cpp
#include <libcli2/filesystem/System.hpp>

class LittleFsSystem : public cli2::filesystem::System
{
public:
    // Lifecycle
    bool mount()   override;
    bool unmount() override;
    bool format()  override;

    // File-system operations
    bool remove(etl::string_view path)                          override;
    bool rename(etl::string_view oldPath, etl::string_view newPath) override;
    bool mkdir(etl::string_view path)                           override;

    // Query
    etl::optional<cli2::filesystem::Info> getInfo(
        etl::string_view path) override;

    // Storage stats (for du)
    size_t getAllocatedBlocks() override;
    size_t getBlockCount()      override;

    // Handle factories – return a pointer to a statically allocated object
    cli2::filesystem::File*      createFileHandle(
        etl::string_view path) override;
    cli2::filesystem::Directory* createDirectoryHandle(
        etl::string_view path) override;
};
```

### File Interface

`cli2::filesystem::File` represents an open file handle:

```cpp
class MyFile : public cli2::filesystem::File
{
public:
    bool   open(unsigned flags = READ_ONLY) override;
    void   close()                          override;
    bool   isOpen()                         override;
    size_t getSize()                        override;

    bool   write(etl::span<const uint8_t> data) override;
    size_t read (etl::span<uint8_t> buf)         override; // returns bytes read

    bool   rewind()                                    override;
    bool   seek  (size_t offset, Origin origin)        override;
    size_t tell  ()                                    override;
    bool   sync  ()                                    override;
    bool   truncate(size_t size)                       override;

    etl::string_view getPath() override;
};
```

**Open flags** are OR-combined:

| Flag | Value | Meaning |
|---|---|---|
| `READ_ONLY` | `0x001` | Open for reading |
| `WRITE_ONLY` | `0x002` | Open for writing |
| `READ_WRITE` | `0x003` | Open for reading and writing |
| `CREATE` | `0x100` | Create the file if it does not exist |
| `EXCLUSIVE` | `0x200` | Fail if the file already exists |
| `TRUNCATE` | `0x400` | Truncate to zero length on open |
| `APPEND` | `0x800` | Seek to end before every write |

### Directory Interface

```cpp
class MyDirectory : public cli2::filesystem::Directory
{
public:
    bool open()  override;
    void close() override;

    // Return next entry, or etl::nullopt at end-of-directory
    etl::optional<cli2::filesystem::Info> read() override;
};
```

`cli2::filesystem::Info` carries:

```cpp
struct Info
{
    enum class Type { FILE, DIRECTORY };
    Type type;
    etl::string<MAX_PATH_LENGTH> name;  // entry name (not full path)
    size_t size;                         // bytes (0 for directories)
};
```

### POSIX Example

A complete POSIX (`fopen` / `opendir`) reference implementation is provided in [`example/PosixFilesystem.cpp`](example/PosixFilesystem.cpp) and [`example/PosixFilesystem.hpp`](example/PosixFilesystem.hpp).  It wraps Linux file APIs and is used by the host-side example application.

---

## Writing a Custom Program

### Minimal Program

```cpp
#include <libcli2/Program.hpp>

class Hello : public cli2::Program
{
public:
    Hello() : Program("hello", "Print a greeting") {}

    etl::string_view getSynopsis() const override
    {
        return "hello [name]";
    }

    int run(const cli2::Arguments& args, cli2::ProgramContext& ctx) override
    {
        ctx.output.write("Hello, ");
        ctx.output.write(args.size() > 1 ? args[1] : etl::string_view("world"));
        ctx.output.write("!\r\n");
        return 0;
    }
};
```

Register it once:

```cpp
Hello hello;
terminal->addProgram(hello);
```

The program is now available as `hello` at the prompt and in pipes, and `man hello` will display its synopsis.

---

### Using Options (Getopt)

Override `getOptions()` so that `man` can document the flags:

```cpp
#include <libcli2/Program.hpp>
#include <libcli2/Getopt.hpp>

class Repeat : public cli2::Program
{
public:
    Repeat() : Program("repeat", "Print text N times") {}

    cli2::OptionList getOptions() const override
    {
        return {{{ 'n', true,  "count", "number of repetitions (default 1)" },
                  { 'u', false, "",      "uppercase output" }}};
    }

    etl::string_view getSynopsis() const override
    {
        return "repeat [-n <count>] [-u] <text>";
    }

    int run(const cli2::Arguments& args, cli2::ProgramContext& ctx) override
    {
        int  count = 1;
        bool upper = false;

        cli2::Getopt opt(args, "n:u");
        int c;
        while ((c = opt.next()) != -1)
        {
            if (c == 'n')
            {
                // simple atoi – no stdlib needed
                for (char ch : opt.getOptarg())
                    count = count * 10 + (ch - '0');
            }
            else if (c == 'u') upper = true;
        }

        const int firstArg = opt.optind();
        if (firstArg >= static_cast<int>(args.size()))
        {
            ctx.error.write("repeat: missing text\r\n");
            return 1;
        }

        for (int i = 0; i < count; ++i)
        {
            for (int a = firstArg; a < static_cast<int>(args.size()); ++a)
            {
                for (char ch : args[a])
                    ctx.output.putChar(upper
                        ? (ch >= 'a' && ch <= 'z' ? ch - 32 : ch)
                        : ch);
                ctx.output.putChar(' ');
            }
            ctx.output.write("\r\n");
        }
        return 0;
    }
};
```

---

### Reading stdin

A program that works both with file arguments and as a pipe receiver:

```cpp
int run(const cli2::Arguments& args, cli2::ProgramContext& ctx) override
{
    if (args.size() > 1)
    {
        // file mode
        auto& fs = ctx.getFilesystem();
        for (size_t i = 1; i < args.size(); ++i)
        {
            cli2::Path path;
            cli2::internal::PathUtils::resolve(ctx.cwd, args[i], path);
            auto* file = fs.createFileHandle(path);
            if (file && file->open(cli2::filesystem::File::READ_ONLY))
            {
                etl::array<uint8_t, 64> buf;
                size_t got;
                while ((got = file->read(
                    etl::span<uint8_t>(buf.data(), buf.size()))) > 0)
                {
                    processBytes(buf.data(), got, ctx);
                }
                file->close();
            }
        }
    }
    else if (ctx.hasInput())
    {
        // pipe / stdin mode
        auto& in = ctx.getInput();
        while (in.available())
            processChar(in.getChar(), ctx);
    }
    return 0;
}
```

---

### Using the Filesystem

```cpp
int run(const cli2::Arguments& args, cli2::ProgramContext& ctx) override
{
    if (!ctx.hasFilesystem())
    {
        ctx.error.write("myprog: no filesystem available\r\n");
        return 1;
    }
    auto& fs = ctx.getFilesystem();

    cli2::Path path;
    cli2::internal::PathUtils::resolve(ctx.cwd, args[1], path);

    // Query metadata
    auto info = fs.getInfo(path);
    if (!info.has_value())
    {
        ctx.error.write("myprog: not found\r\n");
        return 1;
    }

    // Open for reading
    auto* file = fs.createFileHandle(path);
    if (!file || !file->open(cli2::filesystem::File::READ_ONLY))
    {
        ctx.error.write("myprog: cannot open file\r\n");
        return 1;
    }

    etl::array<uint8_t, 64> buffer;
    size_t bytes;
    while ((bytes = file->read(
        etl::span<uint8_t>(buffer.data(), buffer.size()))) > 0)
    {
        // process buffer[0..bytes-1]
    }
    file->close();
    return 0;
}
```

---

### Full-Screen / Raw-Key Programs

```cpp
class FullScreenProg : public cli2::Program
{
    cli2::Terminal* term;
public:
    explicit FullScreenProg(cli2::Terminal* t)
        : Program("viewer", "Full-screen viewer"), term(t) {}

    int run(const cli2::Arguments& args, cli2::ProgramContext& ctx) override
    {
        // Enter raw-key mode
        term->setRawKeyHandler(
            [](void* self, const cli2::Key& key)
            {
                auto* p = static_cast<FullScreenProg*>(self);
                p->onKey(key);
            },
            this);

        // Draw initial screen …
        draw(ctx.output);

        // The terminal now calls onKey() for every keystroke.
        // When the user presses 'q':
        //   term->clearRawKeyHandler();
        //   term->reprompt();
        return 0;
    }

private:
    void onKey(const cli2::Key& key)
    {
        if (key.code == cli2::KeyCode::CHAR && key.ch == 'q')
        {
            term->clearRawKeyHandler();
            term->reprompt();
        }
        // … handle arrow keys, page up/down, etc.
    }

    void draw(cli2::OutputStream& out) { /* … */ }
};
```

---

## Configuration Reference

All compile-time limits live in [`cli2/libcli2/Configuration.hpp`](cli2/libcli2/Configuration.hpp).  Adjust them to match your target's RAM budget.

| Constant | Default | Description |
|---|---|---|
| `MAX_ARGUMENTS` | `16` | Maximum number of arguments per command |
| `MAX_ARGUMENT_LENGTH` | `64` | Maximum length of a single argument (characters) |
| `MAX_LINE_LENGTH` | `256` | Maximum command-line length (characters) |
| `MAX_HISTORY_ENTRIES` | `16` | Depth of the command history ring buffer |
| `MAX_PROGRAMS` | `32` | Maximum number of registered programs |
| `MAX_PIPE_STAGES` | `4` | Maximum number of stages in a pipeline |
| `PIPE_BUFFER_SIZE` | `512` | Size of the inter-stage pipe buffer (bytes) |
| `MAX_PATH_LENGTH` | `128` | Maximum filesystem path length (characters) |
| `MAX_PROMPT_LENGTH` | `48` | Maximum prompt string length (characters) |
| `MAX_DIR_ENTRIES` | `64` | Maximum directory entries read by `ls` / `tree` |
| `MAX_OPTIONS` | `8` | Maximum declared options per program |

**Rough RAM estimate** (defaults, 32-bit target):

```
LineEditor buffer:   256 B  (MAX_LINE_LENGTH)
History ring:        256 × 16 = 4 096 B
Pipe buffer:         512 B
Program registry:    32 × 4 = 128 B  (pointers)
────────────────────────────────────────
Approximate total:   ~5 KB  (no filesystem handles)
```

---

## Building

The project uses a recursive GNU Make build system.  New `.cpp` files placed in `cli2/libcli2/programs/` are automatically discovered by a wildcard rule — no `Makefile` edits are required.

```bash
# Build everything (library + tests + example)
make

# Library only
cd cli2 && make

# Example only
cd example && make

# Clean all build artifacts
make clean
```

Compiler, flags, and includes are controlled by files in the [`make/`](make/) directory.

### Cross-compilation

Override `PLATFORM` to target a different architecture:

```bash
make PLATFORM=ArmM4          # Cortex-M4
make PLATFORM=ArmM7          # Cortex-M7
make PLATFORM=ArmA9-Linux    # Cortex-A9 Linux
make PLATFORM=Rpi64          # Raspberry Pi (64-bit)
```

Available platform definitions: [`make/platform/`](make/platform/).

### Compiler requirements

- GCC ≥ 8 or Clang ≥ 7 with C++17 support.
- No OS-specific headers are required for the library itself.  The POSIX example requires a Linux host.

---

## Running the Tests

Tests use the [CppUTest](https://cpputest.github.io/) framework and live in [`cli2/tests/`](cli2/tests/).

```bash
cd cli2 && make test
# or run the binary directly:
./bin/Pc32/debug/tests
```

Expected output:

```
OK (152 tests, 152 ran, 518 checks, 0 ignored, 0 filtered out)
```

### Test modules

| File | Module | What is tested |
|---|---|---|
| `OutputStream.test.cpp` | `OutputStream` | `write`, `writeInt`, `writeUInt`, formatting |
| `InputStream.test.cpp` | `InputStream` | `read`, `available`, `getLine` |
| `Getopt.test.cpp` | `Getopt` | Short flags, argument parsing, error cases |
| `PipeBuffer.test.cpp` | `PipeBuffer` | Ring-buffer read/write, wrap-around, overflow |
| `PathUtils.test.cpp` | `PathUtils` | `resolve`, `basename`, `dirname`, normalisation |
| `History.test.cpp` | `History` | `push`, navigation, wrap-around |
| `AnsiParser.test.cpp` | `AnsiParser` | VT-100 escape sequences, arrow keys, Ctrl codes |
| `CommandParser.test.cpp` | `CommandParser` | Tokenisation, pipe splitting, quoting |
| `LineEditor.test.cpp` | `LineEditor` | Insert, delete, cursor movement, history recall |

### Test helpers

| File | Purpose |
|---|---|
| `tests/mock/StringOutputStream.hpp` | `StringOutputStream<N>` — captures output into an `etl::string` |
| `tests/mock/StringInputStream.hpp` | `StringInputStream` — feeds a `const char*` as input |

> **Important:** CppUTest headers must be included **last** in every test file, after all ETL and project headers.  CppUTest redefines `new`/`delete` and conflicts with ETL's placement-new if included first.

---

## Dependencies

Both dependencies are vendored in the repository and compiled from source — no external package manager is needed.

| Library | Version | Location | Purpose |
|---|---|---|---|
| [ETL — Embedded Template Library](https://www.etlcpp.com/) | 20.x | `external/etl/` | Heap-free containers (`etl::string`, `etl::vector`, `etl::array`, `etl::queue`, …) |
| [CppUTest](https://cpputest.github.io/) | 4.x | `external/CppUTest/` | Unit-test framework (build / test only, not linked into the library) |

---

## License

Copyright © 2026 Adrian Szczepanski.

This library is distributed under the terms of the **GNU Lesser General Public License, version 2.1** or (at your option) any later version.  
See the [LICENSE](LICENSE) file for the complete text.

In short: you may link libcli2 into proprietary or closed-source firmware **without** being required to release your application's source code, as long as users can replace the libcli2 portion with a modified version.  Any modifications to libcli2 itself must be distributed under the same LGPL terms.
