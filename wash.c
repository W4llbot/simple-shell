#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

// Function declarations for builtin shell commands
int wash_cd(char **args);
int wash_help(char **args);
int wash_exit(char **args);

// List of builtin shell commands
char *builtin_str[] = {
    "cd",
    "help",
    "exit"
};

int (*builtin_func[])(char**) = {
    &wash_cd,
    &wash_help,
    &wash_exit
};

int wash_num_builtins()
{
    return sizeof(builtin_str) / sizeof(builtin_str[0]);
}

// Builtin function implementations
int wash_cd(char **args)
{
    if (args[1] == NULL) {
        fprintf(stderr, "wash: expected argument for \"cd\"\n");
    } else {
        if (chdir(args[1]) != 0) {
            perror("lsh");
        }
    }
    return 1;
}

int wash_help(char **args)
{
    printf("W4llbot's WASH\n");
    printf("Type programs name's and arguments before hitting enter\n");
    printf("The following are built in\n");

    for (int i = 0; i < wash_num_builtins(); i++) {
        printf("\t%s\n", builtin_str[i]);
    }

    printf("Use man command for information on other programs\n");
    return 1;
}

int wash_exit(char **args)
{
    return 0;
}

int wash_launch(char **args)
{
    pid_t pid, wpid;
    int status;

    pid = fork();

    if (pid == 0) {
        // Child process
        if (execvp(args[0], args) == -1) {
            perror("wash");
        }
        exit(EXIT_FAILURE);
    } else if (pid <= 0) {
        // Error forking
        perror("wash");
    } else {
        // Parent process
        do {
            wpid = waitpid(pid, &status, WUNTRACED);
        } while (!WIFEXITED(status) && !WIFSIGNALED(status));
    }

    return 1;
}

int wash_execute(char **args)
{
    if (args == NULL) return 1;

    for (int i = 0; i < wash_num_builtins(); i++) {
        if (strcmp(args[0], builtin_str[i]) == 0) {
            return (*builtin_func[i])(args);
        }
    }

    return wash_launch(args);
}

// getline() pretty much does this work for us
// This funcion is written from scratch mainly for educational purposes
#define WASH_RL_BUFSIZE 1024
char *wash_read_line()
{
    int bufsize = WASH_RL_BUFSIZE;
    int position = 0;
    char *buffer = malloc(sizeof(char) * bufsize);

    if (!buffer) {
        fprintf(stderr, "wash: allocation error\n");
        exit(EXIT_FAILURE);
    }

    while (1) {
        // Read a character
        int c = getchar();

        // If we hit EOF, replace with nul char and return
        if (c == EOF || c == '\n') {
            buffer[position] = '\0';
            return buffer;
        } else {
            buffer[position] = c;
        }
        position++;

        // If exeeded buffer, reallocate
        if (position >= bufsize) {
            bufsize += WASH_RL_BUFSIZE;
            buffer = realloc(buffer, sizeof(char) * bufsize);
            if (!buffer) {
                fprintf(stderr, "wash: reallocation error\n");
                exit(EXIT_FAILURE);
            }
        }
    }
}

#define WASH_TOK_BUFSIZE 64
#define WASH_TOK_DELIM " \t\n\r\a"
char **wash_split_line(char *line)
{
    int bufsize = WASH_TOK_BUFSIZE;
    int position = 0;
    char **tokens = malloc(sizeof(char*) * bufsize);
    char *token;

    if (!tokens) {
        fprintf(stderr, "wash: allocation error\n");
        exit(EXIT_FAILURE);
    }

    token = strtok(line, WASH_TOK_DELIM);
    while(token != NULL) {
        tokens[position] = token;
        position++;

        if (position >= bufsize) {
            bufsize += WASH_TOK_BUFSIZE;
            tokens = realloc(tokens, sizeof(char*) * bufsize);
            if (!tokens) {
                fprintf(stderr, "wash: reallocation error");
                exit(EXIT_FAILURE);
            }
        }

        token = strtok(NULL, WASH_TOK_DELIM);
    }

    tokens[position] = NULL;
    return tokens;
}

#define WASH_PROMPT ">"

void wash_loop(void)
{
    char *line;
    char **args;
    int status = 1;

    do {
        printf(WASH_PROMPT);
        line = wash_read_line();
        args = wash_split_line(line);
        status = wash_execute(args);

        // printf("args: ");
        // for(int i = 0; args[i] != NULL; i++) {
        //     printf("%s, ", args[i]);
        // }
        // printf("\n");

        free(line);
        free(args);
    } while (status);
}

int main(int argc, char *argv[])
{
    // Load config files if any
    // Run command loop
    wash_loop();
    // Perform shutdown/cleanup

    return EXIT_SUCCESS;
}
