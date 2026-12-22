#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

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

        // Trim trailing whitespace for a clean match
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
