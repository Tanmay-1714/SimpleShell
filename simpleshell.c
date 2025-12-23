#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <sys/time.h>
#include <signal.h>
#include <time.h>
#include <errno.h>

// ==================== CONSTANTS ====================
#define MAX_CMD 1024        // aik command ki max length
#define MAX_ARGS 64         // aik command me max arguments
#define MAX_PATH 1024       // file path ki max length
#define PROMPT "MTAwesomeShell ~"  // shell prompt.lesssgooooo!

// ==================== STRUCTURES ====================
//Lets Revise DSA
typedef struct HistoryNode {
    int id;                      
    char *command;
    pid_t pid;                
    time_t start_time;           
    time_t end_time;             
    double duration;            
    int exit_status;             
    struct HistoryNode *next;    
} HistoryNode;

// ==================== GLOBAL VARIABLES ====================
HistoryNode *history_head = NULL;   // ll ka pehla node
HistoryNode *history_tail = NULL;   //end of ll 
int history_count = 0;               
int should_exit = 0;                 
extern char **environ;               // environment variables ki list 

// ==================== FUNCTION DECLARATIONS ====================

void setup_signals();
void handle_signal(int sig);
char *find_in_path(char *cmd);
int execute_single_command(char **args);
int execute_with_pipes(char *cmd);
void launch(char *cmd);
void add_to_history(char *cmd, pid_t pid, time_t start, time_t end, int status);
void show_history();
void clean_history();
char **tokenize(char *line, int *count);
void free_tokens(char **tokens, int count);
char *trim_whitespace(char *str);
char *copy_string(char *str);
int handle_builtin(char **args);

// ==================== UTILITY FUNCTIONS ====================

char *copy_string(char *str) {
    if (!str) return NULL;
    int len = strlen(str) + 1;
    char *copy = malloc(len);
    if (!copy) {
        perror("malloc failed");
        return NULL;
    }
    strcpy(copy, str);
    return copy;
}
//SAAF SAFAI 
char *trim_whitespace(char *str) {
    if (!str) return NULL;
    while (*str == ' ' || *str == '\t' || *str == '\n') str++;
    if (*str == '\0') return str;
    char *end = str + strlen(str) - 1;
    while (end > str && (*end == ' ' || *end == '\t' || *end == '\n')) end--;
    *(end+1) = '\0';
    return str;
}

// ==================== TOKENIZATION ====================
char **tokenize(char *line, int *count) {
    if (!line) return NULL;
    if(!count) return NULL;

    int capacity = 8;//shuru me 8 tokens k liye jagah
    char **tokens = malloc(capacity*sizeof(char *));
    if(!tokens) {
        perror("malloc failed");
        return NULL;
    }
    char *line_copy = copy_string(line);
    if (!line_copy) {
        free(tokens);
        return NULL;
    }
    
    *count = 0;
    char *token = strtok(line_copy, " \t\n");
    
    while (token) {
        if (*count >= capacity-1) {//agar tokens array bhar gya h to uska size double krdo
            capacity *= 2;
            char **new_tokens = realloc(tokens, capacity * sizeof(char *));
            if (!new_tokens) {
                perror("realloc failed");
                free_tokens(tokens, *count);
                free(line_copy);
                return NULL;
            }
            tokens = new_tokens;
        }
        tokens[*count] = copy_string(token);
        if (!tokens[*count]) {
            free_tokens(tokens, *count);
            free(line_copy);
            return NULL;
        }
        (*count)++;
        
        token = strtok(NULL, " \t\n");
    }
    
    tokens[*count] = NULL;  // Null terminate for execvp
    free(line_copy);
    return tokens;
}

void free_tokens(char **tokens, int count) {
    if (!tokens) return;
    for (int i = 0; i < count; i++) {
        free(tokens[i]);
    }
    free(tokens);
}

// ==================== PATH RESOLUTION ====================
//just like which command in linux
char *find_in_path(char *cmd) {
    if (!cmd) return NULL;
    
    // If absolute or relative path, check directly
    if (cmd[0] == '/' || cmd[0] == '.') {//already path h
        if (access(cmd, X_OK) == 0) {
            return copy_string(cmd);
        }
        return NULL;
    }
    
    // Search in PATH
    char *path_env=getenv("PATH");
    if (!path_env) return NULL;
    
    char *path_copy=copy_string(path_env);
    if (!path_copy) return NULL;
    
    char *dir=strtok(path_copy, ":");
    char full_path[MAX_PATH];
    
    while (dir) {
        snprintf(full_path, MAX_PATH, "%s/%s", dir, cmd);
        
        if (access(full_path, X_OK) == 0) {
            free(path_copy);
            return copy_string(full_path);
        }
        
        dir = strtok(NULL, ":");
    }
    
    free(path_copy);
    return NULL;
}

// ==================== HISTORY MANAGEMENT ====================

void add_to_history(char *cmd, pid_t pid, time_t start, time_t end, int status) {
    HistoryNode *node = malloc(sizeof(HistoryNode));
    if (!node) {
        perror("malloc failed");
        return;
    }
    
    history_count++;
    node->id = history_count;
    node->command = copy_string(cmd);
    node->pid = pid;
    node->start_time = start;
    node->end_time = end;
    node->duration = difftime(end, start);
    node->exit_status = status;
    node->next = NULL;
    
    if (!history_head) {
        history_head = history_tail = node;
    }
    else {
        history_tail->next = node;
        history_tail = node;
    }
}

void show_history() {
    if (!history_head) {
        printf("No commands in history\n");
        return;
    }
    
    printf("\n---COMMAND HISTORY---\n");
    printf("%-4s %-30s %-8s %-20s %-20s %-10s %s\n", 
           "No", "Command", "PID", "Start time", "End time", "Duration", "Status");
    printf("---------------------------------------------------------------------\n");
    
    HistoryNode *current = history_head;
    while (current) {
        char start_str[20];
        char end_str[20];
        struct tm *tm_start = localtime(&current->start_time);
        struct tm *tm_end = localtime(&current->end_time);
        
        strftime(start_str, 20, "%H:%M:%S", tm_start);
        strftime(end_str, 20, "%H:%M:%S", tm_end);
        char cmd_display[31];//DISPLAY K LIYE
        strncpy(cmd_display, current->command, 30);
        cmd_display[30] = '\0';
        if (strlen(current->command) > 30) {
            cmd_display[27] = '.';
            cmd_display[28] = '.';
            cmd_display[29] = '.';
        }
        printf("%-4d %-30s %-8d %-20s %-20s %-8.2fs   %s\n",
               current->id, cmd_display, current->pid,
               start_str, end_str, current->duration,
               current->exit_status == 0 ? "SUCCESS" : "FAILED");
        
        current = current->next;
    }
    printf("\n");
}

void clean_history() {
    HistoryNode *current = history_head;
    while (current) {
        HistoryNode *temp = current;
        current = current->next;
        free(temp->command);
        free(temp);
    }
    history_head = history_tail = NULL;
    history_count = 0;
}

// ==================== BUILT-IN COMMANDS ====================

int handle_builtin(char **args) {
    if (!args) return 0;
    if(!args[0]) return 0;
    
    if (strcmp(args[0], "exit") == 0) {//EXIT COMMAND
        printf("\nExiting the Awesome SHELL :C \n");
        show_history();
        clean_history();
        
        int exit_code = args[1] ? atoi(args[1]) : 0;
        exit(exit_code);
    }
    if (strcmp(args[0], "history") == 0) {//HISTORY COMMAND
        show_history();
        return 1;
    }
    if (strcmp(args[0], "env") == 0) {//env command 
        for (int i = 0; environ[i]; i++) {
            printf("%s\n", environ[i]);
        }
        return 1;
    }
    
    return 0;
}

// ==================== COMMAND EXECUTION ====================
int execute_single_command(char **args) {
    if (!args) return -1;
    if(!args[0]) return -1;
    if (handle_builtin(args)) {
        return 0;
    }
    char *cmd_path = find_in_path(args[0]);
    if (!cmd_path) {
        fprintf(stderr, "%s: command not found\n", args[0]);
        return 127;
    }
    
    time_t start_time = time(NULL);//start time record kro
    pid_t pid = fork();//nya process banao
    
    if (pid < 0) {
        perror("fork failed");
        free(cmd_path);
        return -1;
    }
    else if (pid == 0) {
        if (execve(cmd_path, args, environ) == -1) {
            perror("execve failed");
            exit(EXIT_FAILURE);
        }
    }
    else {
    
        int status;
        waitpid(pid, &status, 0);//GOOD PARENTING XD
        time_t end_time = time(NULL);//end time record kro
        char cmd_str[MAX_CMD] = "";
        for (int i = 0; args[i]; i++) {
            strcat(cmd_str, args[i]);
            if (args[i + 1]) strcat(cmd_str, " ");
        }
        //command ki derailed info history me add kro
        int exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
        add_to_history(cmd_str, pid, start_time, end_time, exit_code);
        
        free(cmd_path);
        return exit_code;
    }
    
    free(cmd_path);
    return 0;
}
//the core !
int execute_with_pipes(char *cmd) {
    //command ko pipe k hisab se split krdo
    char *commands[MAX_ARGS];
    int num_cmds = 0;
    char *cmd_copy = copy_string(cmd);
    char *pipe_token = strtok(cmd_copy, "|");
    
    while (pipe_token && num_cmds < MAX_ARGS) {
        commands[num_cmds] = copy_string(trim_whitespace(pipe_token));
        num_cmds++;
        pipe_token = strtok(NULL, "|");
    }
    
    if (num_cmds < 2) {
        //just a bluff ,normal command h
        for (int i = 0; i < num_cmds; i++) {
            free(commands[i]);
        }
        free(cmd_copy);
        
        int token_count;
        char **tokens = tokenize(cmd, &token_count);
        if (tokens) {
            int result = execute_single_command(tokens);
            free_tokens(tokens, token_count);
            return result;
        }
        return -1;
    }
    
    time_t start_time = time(NULL);
    int pipes[2*(num_cmds-1)];//commans-1 pipes chahiye
    for (int i = 0; i < num_cmds - 1; i++) {
        if (pipe(pipes + i * 2) < 0) {
            perror("pipe failed");
            for (int j = 0; j < num_cmds; j++) {
                free(commands[j]);
            }
            free(cmd_copy);
            return -1;
        }
    }
    pid_t pids[num_cmds];//har command k liye process id store krne k liye
    for (int i = 0; i < num_cmds; i++) {
        int token_count;
        char **tokens = tokenize(commands[i], &token_count);
        if (!tokens) continue;
        char *cmd_path = find_in_path(tokens[0]);
        if (!cmd_path) {
            fprintf(stderr, "%s: command not found\n", tokens[0]);
            free_tokens(tokens, token_count);
            continue;
        }
        
        pids[i] = fork();
        
        if (pids[i] == 0) {
            // Child process
            //agr ye pehla command nhi h to input pipe se lena hoga
            if (i>0) {
                dup2(pipes[(i-1)*2], STDIN_FILENO);
            }
            //agr ye last command nhi h to output pipe me bhejna hoga
            if (i<num_cmds-1) {
                dup2(pipes[i*2+1], STDOUT_FILENO);
            }
            
            // Close all pipes
            for (int j = 0; j < 2*(num_cmds-1); j++) {
                close(pipes[j]);
            }
            
            //command execute kro finally
            execve(cmd_path, tokens, environ);
            perror("execve failed");
            exit(EXIT_FAILURE);
        }
        
        free(cmd_path);
        free_tokens(tokens, token_count);
    }
    //parent me bhi
    for (int i = 0; i < 2*(num_cmds-1); i++) {
        close(pipes[i]);
    }
    
    //WAIT FOR BACCHHASSS....
    int final_status = 0;
    for (int i = 0; i < num_cmds; i++) {
        int status;
        waitpid(pids[i], &status, 0);
        if (i == num_cmds-1) {
            final_status = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
        }
    }
    
    time_t end_time = time(NULL);
    add_to_history(cmd, pids[0], start_time, end_time, final_status);
    for (int i = 0; i < num_cmds; i++) {
        free(commands[i]);
    }
    free(cmd_copy);
    
    return final_status;
}

//DECIDE KRTA H KI COMMAND PIPE H YA NORMAL
void launch(char *cmd) {
    if (!cmd || strlen(cmd) == 0) return;
    if (strchr(cmd, '|')) {
        execute_with_pipes(cmd);
    }
    else {
        int token_count;
        char **tokens = tokenize(cmd, &token_count);
        
        if (tokens) {
            execute_single_command(tokens);
            free_tokens(tokens, token_count);
        }
    }
}

// ==================== SIGNAL HANDLING ====================
// CTRL+C HANDLER
void handle_signal(int sig) {
    if (sig == SIGINT) {
        printf("\n\nReceived interrupt signal.Cleaning .\n");
        show_history();
        clean_history();
        exit(0);
    }
}
//thanks to lecture notes 
void setup_signals() {
    struct sigaction sa;
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    
    if (sigaction(SIGINT, &sa, NULL) == -1) {
        perror("sigaction failed");
        exit(EXIT_FAILURE);
    }
}

// ==================== MAIN FUNCTION ====================
int main() {
    setup_signals();
    printf("---Just A SimpleShell---\n");
    printf("Type 'exit' to quit\n\n");
    while (1) {
        printf("%s", PROMPT);
        fflush(stdout);//prompt dikha do
        char *line = NULL;
        size_t len = 0;
        ssize_t nread = getline(&line, &len, stdin);
        
        if (nread == -1) {
            // EOF (CTRL+D)
            printf("\n");
            show_history();
            clean_history();
            free(line);
            break;
        }
        if (line[nread-1] == '\n') {
            line[nread-1] = '\0';
        }
        char *trimmed = trim_whitespace(line);
        if (strlen(trimmed) == 0) {
            free(line);
            continue;
        }
        launch(trimmed);
        free(line);
    }
    
    return 0;
}
