# Custom Unix Shell (C++)

A small command-line shell written in C++ with POSIX system calls. It runs ordinary programs and chains any number of them together with pipes, much like `bash` does under the hood.

## What it does

- Reads commands in a loop until you type `quit`
- Runs any program on your `PATH` using `fork()` + `execvp()`
- Supports multi-stage pipelines, such as `ls -l | grep cpp | wc -l`
- Waits for every process in a pipeline (`waitpid()`) before showing the next prompt

## How pipelines work

For a pipeline of *n* commands the shell:

1. Creates *n − 1* pipes up front with `pipe()`.
2. Forks one child per command.
3. In each child, uses `dup2()` to point `stdin` at the previous pipe's read end and `stdout` at the next pipe's write end.
4. Closes every unused pipe descriptor, so no reader waits forever for EOF.
5. Calls `execvp()` to replace the child with the target program.

The parent closes its copies of the pipes and waits for all children.

[`dup_report.md`](dup_report.md) explains how `dup()` and `dup2()` redirect file descriptors.

## Build and run

Linux or macOS:

```bash
g++ -std=c++17 -o myshell shell.cpp
./myshell
```

## Concepts covered

Process creation · program execution · inter-process communication · file-descriptor redirection
