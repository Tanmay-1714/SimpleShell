# Shell Implementation Summary

## Overview
A custom shell implementation in C with command execution, piping, and history tracking using linked lists.

## Key Features
- Command parsing and tokenization using strtok()
- Process execution with fork() and execve()
- Pipeline support for multiple commands connected with |
- Command history stored in linked list with timing information
- Built-in commands: exit, history, env
- Signal handling for Ctrl+C interruption
- PATH resolution for finding executables

## Main Components

### Data Structure
- HistoryNode: Linked list node storing command details (id, command, pid, timestamps, exit status)

### Core Functions
- tokenize(): Splits input into arguments array
- find_in_path(): Locates executable files in system PATH
- execute_single_command(): Forks process and runs single command
- execute_with_pipes(): Handles pipeline commands with multiple processes
- add_to_history(): Adds command record to linked list
- show_history(): Displays formatted command history

### Process Flow
1. Read user input with getline()
2. Trim whitespace and check for empty input
3. Detect pipes (|) in command
4. If pipes present: create multiple processes with pipe connections
5. If no pipes: tokenize and execute single command
6. Record execution details in history
7. Wait for child processes to complete

### Built-in Commands
- exit: Shows history and terminates shell
- history: Displays all executed commands with details
- env: Shows environment variables

### Signal Handling
- SIGINT (Ctrl+C): Displays history and exits gracefully
- EOF (Ctrl+D): Shows history and exits

### Memory Management
- Dynamic allocation for tokens and command strings
- Proper cleanup of linked list nodes
- Free allocated memory before exit

## Technical Details
- Uses execve() instead of execvp() for better control
- Implements proper pipe file descriptor management
- Tracks command execution time and exit status
- Supports relative and absolute path execution
- Handles command not found errors
