#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

static char *dup_range(const char *start, size_t len);
char **tokenize(const char *input, size_t *out_count);
void free_tokens(char **tokens);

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
            // force bytes out to termnial immediately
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
        char **tokens = tokenize(cmd, &count);
        if (!tokens) {
            fprintf(stderr, "myshell: allocation failed\n");
            continue;
        }

        if (count == 0) {
            free_tokens(tokens);
            continue;
        }

        if (strcmp(tokens[0], "exit") == 0) {
            if (interactive) {
                printf("bye\n");
                fflush(stdout);
            }
            free_tokens(tokens);
            break;
        }

        for (size_t i = 0; i < count; i++) {
            printf("tok[%zu]: %s\n", i, tokens[i]);
        }

        free_tokens(tokens);

        // Trim trailing whitespace for a clean match
        // eg "exit "
        char *end = cmd + strlen(cmd);
        while (end > cmd && (end[-1] == ' ' || end[-1] == '\t')) {
            end--;
        }
        *end = '\0';

        // Handle built-in exit
        if (strcmp(cmd, "exit") == 0) {
            if (interactive){
                printf("bye!\n");
                fflush(stdout);
            }
        }
        break;
    }

    free(line);
    return 0;
}

// copies each token into array and add null eg ls\0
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
// then dup_range copies each token into array eg // eg tokens[0] = ls\0
char **tokenize(const char *input, size_t *out_count) {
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
                if (*p == '\0') { // echo hello'\''\n' newline gets replaced with null. if at end, realloc and put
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