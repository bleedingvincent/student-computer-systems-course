#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define LINE_MAX_LEN 1024
#define MAX_ARGS 64

static void trim_newline(char *s)
{
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r')) {
        s[len - 1] = '\0';
        len--;
    }
}

static int parse_tokens(char *cmd_str, char *argv[], int max_args)
{
    int argc = 0;
    char *token = strtok(cmd_str, " \t");

    while (token != NULL && argc < max_args - 1) {
        argv[argc++] = token;
        token = strtok(NULL, " \t");
    }

    argv[argc] = NULL;
    return argc;
}

static void setup_child_signals(void)
{
    struct sigaction sa = {0};
    sa.sa_handler = SIG_DFL;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
}

static int apply_output_redirection(const char *filename)
{
    int fd = open(filename, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd == -1) {
        perror("open");
        return -1;
    }

    if (dup2(fd, STDOUT_FILENO) == -1) {
        perror("dup2");
        close(fd);
        return -1;
    }

    close(fd);
    return 0;
}

static void run_single_command(char *cmd_part, const char *outfile)
{
    char *argv[MAX_ARGS];
    int argc = parse_tokens(cmd_part, argv, MAX_ARGS);
    if (argc == 0) {
        return;
    }

    if (strcmp(argv[0], "cd") == 0) {
        const char *target = (argv[1] != NULL) ? argv[1] : getenv("HOME");
        if (target == NULL || chdir(target) == -1) {
            perror("cd");
        }
        return;
    }

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return;
    }

    if (pid == 0) {
        setup_child_signals();

        if (outfile != NULL) {
            if (apply_output_redirection(outfile) == -1) {
                _exit(EXIT_FAILURE);
            }
        }

        execvp(argv[0], argv);
        perror("execvp");
        _exit(EXIT_FAILURE);
    }

    int status;
    if (waitpid(pid, &status, 0) == -1) {
        perror("waitpid");
    }
}

static void run_pipeline(char *left_str, char *right_str)
{
    char *left_argv[MAX_ARGS];
    char *right_argv[MAX_ARGS];

    int left_argc = parse_tokens(left_str, left_argv, MAX_ARGS);
    int right_argc = parse_tokens(right_str, right_argv, MAX_ARGS);

    if (left_argc == 0 || right_argc == 0) {
        fprintf(stderr, "Invalid pipeline command\n");
        return;
    }

    int pipefd[2];
    if (pipe(pipefd) == -1) {
        perror("pipe");
        return;
    }

    pid_t child1 = fork();
    if (child1 == -1) {
        perror("fork");
        close(pipefd[0]);
        close(pipefd[1]);
        return;
    }

    if (child1 == 0) {
        setup_child_signals();

        if (dup2(pipefd[1], STDOUT_FILENO) == -1) {
            perror("dup2");
            close(pipefd[0]);
            close(pipefd[1]);
            _exit(EXIT_FAILURE);
        }

        close(pipefd[0]);
        close(pipefd[1]);

        execvp(left_argv[0], left_argv);
        perror("execvp");
        _exit(EXIT_FAILURE);
    }

    pid_t child2 = fork();
    if (child2 == -1) {
        perror("fork");
        close(pipefd[0]);
        close(pipefd[1]);
        waitpid(child1, NULL, 0);
        return;
    }

    if (child2 == 0) {
        setup_child_signals();

        if (dup2(pipefd[0], STDIN_FILENO) == -1) {
            perror("dup2");
            close(pipefd[0]);
            close(pipefd[1]);
            _exit(EXIT_FAILURE);
        }

        close(pipefd[0]);
        close(pipefd[1]);

        execvp(right_argv[0], right_argv);
        perror("execvp");
        _exit(EXIT_FAILURE);
    }

    close(pipefd[0]);
    close(pipefd[1]);

    if (waitpid(child1, NULL, 0) == -1) {
        perror("waitpid child1");
    }
    if (waitpid(child2, NULL, 0) == -1) {
        perror("waitpid child2");
    }
}

int main(void)
{
    struct sigaction ignore_sa = {0};
    ignore_sa.sa_handler = SIG_IGN;
    sigemptyset(&ignore_sa.sa_mask);
    sigaction(SIGINT, &ignore_sa, NULL);

    char line[LINE_MAX_LEN];

    while (1) {
        printf("myshell> ");
        fflush(stdout);

        if (fgets(line, sizeof(line), stdin) == NULL) {
            printf("\n");
            break;
        }

        trim_newline(line);

        if (line[0] == '\0') {
            continue;
        }

        /* Перевірка на вихід (без зайвих пробілів навколо) */
        char copy_for_exit[LINE_MAX_LEN];
        strncpy(copy_for_exit, line, sizeof(copy_for_exit) - 1);
        copy_for_exit[sizeof(copy_for_exit) - 1] = '\0';
        char *first_tok = strtok(copy_for_exit, " \t");
        if (first_tok != NULL && strcmp(first_tok, "exit") == 0) {
            break;
        }

        char *pipe_pos = strchr(line, '|');
        if (pipe_pos != NULL) {
            *pipe_pos = '\0';
            run_pipeline(line, pipe_pos + 1);
            continue;
        }

        char *redir_pos = strchr(line, '>');
        const char *outfile = NULL;
        if (redir_pos != NULL) {
            *redir_pos = '\0';
            char *file_tok = strtok(redir_pos + 1, " \t");
            if (file_tok == NULL) {
                fprintf(stderr, "Missing output file after '>'\n");
                continue;
            }
            outfile = file_tok;
        }

        run_single_command(line, outfile);
    }

    return EXIT_SUCCESS;
}