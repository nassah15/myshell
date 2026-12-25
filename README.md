# MyShell

MyShell is a small command-line shell written in C. It reads commands from standard input, separates them into a command and arguments, runs built-in commands in the shell process, and launches external programs in child processes.

## Features

- **Interactive prompt:** Displays a cyan `⌘` prompt when standard input is a terminal.
- **Command tokenisation:** Splits input on spaces and tabs and supports backslash escaping, including escaped spaces in arguments.
- **Built-in commands:**
  - `cd <directory>` — changes the shell's current working directory.
  - `pwd` — prints the current working directory.
  - `exit` — exits the shell.
- **External commands:** Uses `fork()` and `execvp()` to run programs available through the system's `PATH`.
- **Foreground execution:** Waits for an external command to finish before reading the next command.
- **Script input:** Can read commands from redirected standard input as well as from an interactive terminal.
- **End-of-input handling:** Exits when standard input reaches EOF (Ctrl+D in an interactive session).

## Requirements

- A Unix-like operating system (for example, Linux or macOS).
- A C compiler with support for the POSIX functions used by the program, such as `gcc` or `clang`.

## Build

From the directory containing `shell.c`, compile the program with:

```sh
gcc -Wall -Wextra -std=c11 -o myshell shell.c
```

If your compiler does not expose `getline()` with that command, add the POSIX feature-test macro:

```sh
gcc -D_POSIX_C_SOURCE=200809L -Wall -Wextra -std=c11 -o myshell shell.c
```

## Run

Start the shell:

```sh
./myshell
```

You should see the prompt:

```text
⌘
```

Try a few commands:

```sh
pwd
ls -la
cd ..
pwd
exit
```

Commands that are not built in are looked up and executed using `execvp()`. For example, `ls`, `cat`, and other installed command-line programs can be run if they are available in your `PATH`.

## Run commands from a file

MyShell also accepts commands through standard input redirection:

```sh
./myshell < commands.txt
```

For example, `commands.txt` could contain:

```sh
pwd
ls
cd ..
pwd
exit
```

In non-interactive mode, the interactive prompt and the interactive `bye!` message are not printed.

## Project structure

```text
.
├── shell.c    # Shell implementation
└── myshell    # Compiled executable (after building)
```

## Implementation overview

1. `main()` reads input a line at a time with `getline()`.
2. Leading and trailing line-ending characters are handled, and blank lines are skipped.
3. `tokenise()` converts the input line into a NULL-terminated array of argument strings. It grows its buffers as needed and handles backslash escapes.
4. `execute()` checks for built-ins:
   - `exit` tells the main loop to stop.
   - `cd` calls `chdir()` in the shell process so the directory change persists.
   - `pwd` uses `getcwd()` to print the working directory.
5. For other commands, `execute()` calls `fork()`. The child process calls `execvp()`, while the parent waits for the child with `wait()`.

Allocated input and token memory is freed as the shell processes each command.

## Current limitations

This is a basic shell implementation, not a full POSIX or Bash-compatible shell. The current source does not implement:

- Pipes (`|`).
- Input/output redirection as shell syntax (`>`, `>>`, `<`); input can be redirected by the shell that starts MyShell.
- Background jobs (`&`) or job control.
- Environment-variable expansion (such as `$HOME`).
- Wildcard expansion (such as `*.c`).
- Command chaining or operators (such as `&&`, `||`, and `;`).
- Shell quoting rules for single or double quotes.
- Signal handling and terminal job-control features.

The tokeniser treats spaces and tabs as separators and backslash as an escape character. It does not interpret quoted strings or shell operators.

## Notes

- The source prints each parsed token (`tok[0]`, `tok[1]`, and so on) before executing the command. This is useful for inspecting tokenisation, but it also means token-debugging output appears during normal use.
- A failed external command prints an error using `perror()` and the child exits with status `127`.
- `cd` requires a directory argument; without one, the shell prints `cd: missing argument`.

## License

No license is specified in the provided source files. Add a `LICENSE` file if you intend to distribute this project and want to grant others explicit usage rights.
