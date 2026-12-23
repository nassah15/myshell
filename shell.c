#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/wait.h>

static char *dup_range(const char *start, size_t len);
char **tokenise(const char *input, size_t *out_count);
void free_tokens(char **tokens);
int execute(char **tokens);

int main(void)
{
    char *line = NULL;
    // bytes currently allocated for line
    size_t cap = 0;
    // checks whether stdin is connected to a terminal device
    // eg ./my_shell < script.sh meaning stdin points to the script
    int interactive = isatty(STDIN_FILENO);

    while (1){
        if (interactive) {
            // \033[1;36m = Bold Cyan
            // \033[0m    = Reset color back to normal so user typed command isnt coloured
            printf("\033[1;36m⌘\033[0m ");
            // force bytes out to terminal immediately
            fflush(stdout);
        }
        // read from stdin to line 
        ssize_t nread = getline(&line, &cap, stdin);
        // enter was never hit
        // user hit ctrl+D
        if (nread < 0) {
            if (interactive) {
                printf("bye!");
                fflush(stdout);
                putchar('\n'); 
            }
            break;
        }
        // Strip trailing newline (and optional '\r' for CRLF safety)
        if (nread > 0 && line[nread - 1] == '\n') {
            line[nread - 1] = '\0';
            nread--;
        }
        if (nread > 0 && line[nread - 1] == '\r') {
            line[nread - 1] = '\0';
            nread--;
        }

        // Skip leading whitespace so "  exit  " still works
        char *cmd = line;
        while (*cmd == ' ' || *cmd == '\t') {
            cmd++;
        }

        // Skip empty/whitespace-only lines
        if (*cmd == '\0') {
            continue;
        }

        // how many tokens
        size_t count = 0;
        // holds pointer to pointers of "ls", "-a"
        char **tokens = tokenise(cmd, &count);
        if (!tokens) {
            fprintf(stderr, "myshell: allocation failed\n");
            continue;
        }

        if (count == 0) {
            free_tokens(tokens);
            continue;
        }

        for (size_t i = 0; i < count; i++) {
            printf("tok[%zu]: %s\n", i, tokens[i]);
        }

        int should_exit = execute(tokens);
        free_tokens(tokens);
        if (should_exit){
            break;
        }
    }

    free(line);
    return 0;
}

// copies each token into new pointer and add null eg char *tok = ls\0
static char *dup_range(const char *start, size_t len) {
    char *copy = malloc(len + 1);
    if (!copy) {
        return NULL;
    }
    memcpy(copy, start, len);
    copy[len] = '\0';
    return copy;
}

// returns pointer to array of pointers
// eg **tokens points to pointers of "ls", "-a"
// recieves raw input eg "ls -a" or "ls "
// decides what to do if after space its null marking end of token or beginning of next token
// puts each char into temp buf
// then copy each token pointer into array after dup_range returns pointer to token eg // eg tokens[0] = ls\0
char **tokenise(const char *input, size_t *out_count) {
    // initial cap to hold 8 tokens
    size_t cap = 8;
    size_t count = 0;
    // memory for 8 pointers
    char **tokens = malloc(cap * sizeof(char *));
    if (!tokens) {
        return NULL;
    }

    size_t buf_cap = 64;
    // temp buf for chars
    char *buf = malloc(buf_cap);
    if (!buf) {
        free(tokens);
        return NULL;
    }

    const char *p = input; // raw input eg "ls \n"
    while (*p != '\0') { // find space and break if next is null since token ends with ls
        while (*p == ' ' || *p == '\t') { 
            p++;
        }
        if (*p == '\0') {
            break;
        }

        // track temp buf
        size_t len = 0;
        int in_token = 0;

        while (*p != '\0') { // "ls -a"
            if (*p == ' ' || *p == '\t') { // break on space
                break;
            }
            // p points to an actual token like 'l' or 's'
            in_token = 1;

            if (*p == '\\') { // '\' eg cat my'\' file.txt. escape space with '\' and keep "my file.txt" as one
                p++;
                if (*p == '\0') { // echo hello'\''\n' newline gets replaced with null. if at end, realloc if needed and put
                    if (len + 1 >= buf_cap) {
                        buf_cap *= 2;
                        char *grown = realloc(buf, buf_cap);
                        if (!grown) goto fail;
                        buf = grown;
                    }
                    buf[len++] = '\\';
                    break;
                }
            }

            if (len + 1 >= buf_cap) {
                buf_cap *= 2;
                char *grown = realloc(buf, buf_cap);
                if (!grown) goto fail;
                buf = grown;
            }
            buf[len++] = *p++; // eg buf[0] = l
        }

        if (in_token) {
                char *tok = dup_range(buf, len); // eg ls from buf to new pointer with ls\0 which is 1 token
                if (!tok) goto fail;

                if (count + 2 > cap) {
                    cap *= 2;
                    char **grown = realloc(tokens, cap * sizeof(char *));
                    if (!grown) {
                        free(tok);
                        goto fail;
                    }
                    tokens = grown;
                }
                tokens[count++] = tok; // eg tokens[0] = ls\0
        }
    }

    tokens[count] = NULL;
    free(buf);
    *out_count = count;
    return tokens;

fail:
    for (size_t i = 0; i < count; i++) {
        free(tokens[i]);
    }
    free(tokens);
    free(buf);
    return NULL;
}

// free pointers
void free_tokens(char **tokens) {
    if (!tokens) return;
    for (size_t i = 0; tokens[i] != NULL; i++) {
        free(tokens[i]);
    }
    free(tokens);
}

// command name is first token eg ls the first token
// everything after is argument eg -a -f 
// check if command name is a builtin first
// if not call fork
int execute(char **tokens) {

    if (tokens == NULL || tokens[0] == NULL) {
        return 0;
    }

    if (strcmp(tokens[0], "exit") == 0) {
        if (isatty(STDIN_FILENO)){
            printf("bye!\n");
            fflush(stdout);
        }
        return 1;
    } 
    else if (strcmp(tokens[0], "cd") == 0) {
        if (tokens[1] == NULL) {
            fprintf(stderr, "cd: missing argument\n");
        } else if (chdir(tokens[1]) != 0) {
            perror("cd");
        }
    } 
    else if (strcmp(tokens[0], "pwd") == 0) {
        char cwd[1024];
        if (getcwd(cwd, sizeof(cwd)) != NULL) {
            printf("%s\n", cwd);
        }
        else {
            perror("pwd");
        }
    } 
    // Not a built-in? Run it as a normal external command!
    else {
        pid_t pid = fork();

        if (pid < 0) {
            perror("fork");
            return 0;
        }

        // child process
        else if (pid == 0) {
            // wipe shell code and launch external program like ls
            execvp(tokens[0], tokens);
            perror("Command not found");
            _exit(127);
        } 
        
        else {
            // wait for child to finish before handing back control to parent
            wait(NULL);
        }
    }
    return 0;
}