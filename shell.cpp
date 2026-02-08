/**
 * Custom Shell Implementation
 * 
 * Functional Requirements:
 * 1. Command Execution: Parses and executes commands using execvp.
 * 2. Process Control: Uses fork() for child processes and waitpid() for synchronization.
 * 3. Lifecycle: Persistent loop until 'quit' command.
 * 4. Pipelining: Supports single and multi-level pipes using pipe() and dup2().
 * 
 * System Calls Used:
 * - fork(): Creates a duplicate process (child).
 * - execvp(): Replaces process image with new program.
 * - waitpid(): Waits for state change (termination) of child.
 * - pipe(): Creates a unidirectional data channel.
 * - dup2(): Duplicates a file descriptor (used for redirection).
 * - exit(): Terminates a process.
 */

#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <cstring>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>

// Constants for shell configuration
const std::string PROMPT = "myshell> ";

/**
 * Split a string by a delimiter.
 * Used for splitting input into pipe segments '|' and segment into args ' '.
 */
std::vector<std::string> split(const std::string &s, char delimiter) {
    std::vector<std::string> tokens;
    std::string token;
    std::istringstream tokenStream(s);
    while (std::getline(tokenStream, token, delimiter)) {
        // Remove leading/trailing whitespace if delimiter is pipe
        if (delimiter == '|') {
            size_t first = token.find_first_not_of(" \t");
            size_t last = token.find_last_not_of(" \t");
            if (first == std::string::npos) continue; // Empty token
            tokens.push_back(token.substr(first, (last - first + 1)));
        } else {
            // For spaces, just skip empty tokens created by multiple spaces
            if (!token.empty()) {
                tokens.push_back(token);
            }
        }
    }
    return tokens;
}

/**
 * Execute a pipeline of commands.
 * Supports arbitrary depth of piping: cmd1 | cmd2 | cmd3 ...
 */
void executePipeline(std::vector<std::string> &commands) {
    int numCmds = commands.size();
    std::vector<int> pipefds(2 * (numCmds - 1)); // Vector to hold file descriptors for pipes

    // Create all necessary pipes
    // For n commands, we need n-1 pipes.
    // pipefds[2*i] is read end, pipefds[2*i+1] is write end for i-th pipe.
    for (int i = 0; i < numCmds - 1; i++) {
        if (pipe(pipefds.data() + i * 2) < 0) {
            perror("pipe allocation failed");
            return;
        }
    }

    int j = 0; // index for pipefds
    for (int i = 0; i < numCmds; i++) {
        // Tokenize current command into arguments for execvp
        std::vector<std::string> argsVec = split(commands[i], ' ');
        
        // Convert string vector to char* array for execvp
        // execvp requires a NULL-terminated array of char pointers
        std::vector<char*> args;
        for (auto &s : argsVec) {
            args.push_back(&s[0]);
        }
        args.push_back(nullptr);

        if (args.empty() || args[0] == nullptr) continue;

        // fork() creates a new process
        // Returns 0 to child, child PID to parent, -1 on error.
        pid_t pid = fork();

        if (pid == 0) { // Child Process
            // If not the first command, redirect STDIN from the previous pipe's read end
            if (i > 0) {
                // dup2(oldfd, newfd) duplicates oldfd to newfd.
                // We want stdin (0) to read from the pipe reading end.
                if (dup2(pipefds[(i - 1) * 2], STDIN_FILENO) < 0) {
                    perror("dup2 input failed");
                    exit(EXIT_FAILURE);
                }
            }

            // If not the last command, redirect STDOUT to the current pipe's write end
            if (i < numCmds - 1) {
                // We want stdout (1) to write to the pipe writing end.
                if (dup2(pipefds[i * 2 + 1], STDOUT_FILENO) < 0) {
                    perror("dup2 output failed");
                    exit(EXIT_FAILURE);
                }
            }

            // Close all pipe FDs in child.
            // Good practice: child starts with exact copies of parent's FDs.
            // After dup2, we don't need the original pipe FDs open.
            for (int k = 0; k < 2 * (numCmds - 1); k++) {
                close(pipefds[k]);
            }

            // Execute the command
            // execvp searches for the command in PATH and replaces current process memory space
            if (execvp(args[0], args.data()) < 0) {
                perror("execvp failed");
                exit(EXIT_FAILURE);
            }
        } else if (pid < 0) { // Fork Failed
            perror("fork failed");
            return;
        }
        // Parent Process continues loop to fork next child
    }

    // Parent closes all pipe FDs.
    // IMPORTANT: If parent keeps write ends open, children might wait forever for EOF.
    for (int i = 0; i < 2 * (numCmds - 1); i++) {
        close(pipefds[i]);
    }

    // Wait for all children to finish
    // This ensures serialization of the shell's prompt (shell waits for pipeline to complete)
    for (int i = 0; i < numCmds; i++) {
        wait(nullptr); 
    }
}

int main() {
    std::string input;

    while (true) {
        // Display Prompt
        std::cout << PROMPT;
        
        // Read Input
        if (!std::getline(std::cin, input)) {
            // Handle EOF (Ctrl+D)
            std::cout << "\nLogging out...\n";
            break;
        }

        if (input.empty()) continue;

        // Check for termination command
        if (input == "quit") {
            std::cout << "Exiting shell...\n";
            break;
        }

        // Parsing: Split by pipe symbol '|' first to identify pipeline stages
        std::vector<std::string> commands = split(input, '|');

        if (commands.empty()) continue;

        // Execute commands
        executePipeline(commands);
    }

    return 0;
}
