# Understanding `dup` and `dup2` System Calls in Unix

This report explains the functionality of `dup` and `dup2` system calls, which are fundamental for I/O redirection and inter-process communication (IPC) in Unix-like operating systems.

## 1. File Descriptors Overview
In Unix, every open file, network connection, or IPC channel is represented by a non-negative integer called a **File Descriptor (FD)**.
The standard FDs for a process are:
- `0`: Standard Input (stdin)
- `1`: Standard Output (stdout)
- `2`: Standard Error (stderr)

The OS maintains a **File Descriptor Table** per process, mapping these integers to underlying system file objects (e.g., pipes, files, sockets).

## 2. The `dup()` System Call
`int dup(int oldfd);`

`dup()` creates a copy of the file descriptor `oldfd`, using the **lowest-numbered unused** file descriptor available.

**Example Scenario**:
If we open a file and it gets FD `3`, and we call `dup(3)`. If FD `4` is free, `dup` returns `4`. Now, both FD `3` and FD `4` point to the same open file description. Writing to 3 is the same as writing to 4.

## 3. The `dup2()` System Call
`int dup2(int oldfd, int newfd);`

`dup2()` is more precise. It duplicates `oldfd` specifically to `newfd`.
- If `newfd` was already open, it is silently closed first.
- If `newfd` equals `oldfd`, nothing happens.
- It is commonly used to redirect stdin/stdout.

## 4. Visualizing Duplication (Redirecting stdout)

Suppose we want to redirect standard output (FD 1) to a file (FD 3).

**Initial State**:
```
FD Table
+---+            +-------------+
| 0 | ---------> | Keyboard    |
+---+            +-------------+
| 1 | ---------> | Screen      |
+---+            +-------------+
| 2 | ---------> | Screen      |
+---+            +-------------+
| 3 | ---------> | log.txt     |
+---+            +-------------+
```

**Executing `dup2(3, 1)`**:
1. OS checks if FD 1 is open. It is (Screen).
2. OS closes FD 1.
3. OS copies the pointer from FD 3 to FD 1.

**Final State**:
```
FD Table
+---+            +-------------+
| 0 | ---------> | Keyboard    |
+---+            +-------------+
| 1 | --+        | Screen (closed)
+---+   |        +-------------+
| 2 | --|------> | Screen      |
+---+   |        +-------------+
| 3 | --+------> | log.txt     |
+---+            +-------------+
```
Now, any `printf(...)` or `cout << ...` which writes to FD 1 will technically write to the file object pointed to by FD 3 (`log.txt`).

## 5. Usage in Piping

In the context of the shell project, `dup2` is critical for connecting pipeline stages.
Code snippet from our `shell.cpp`:

```cpp
if (i < numCmds - 1) {
    // We want stdout (1) to write to the pipe writing end.
    // pipefds[i * 2 + 1] holds the write-end of the pipe.
    dup2(pipefds[i * 2 + 1], STDOUT_FILENO);
}
```

This replaces the child process's standard output with the write-end of the pipe, so that the output of `cmd1` goes into the pipe buffer instead of the terminal screen, waiting to be read by `cmd2`.
