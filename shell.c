#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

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
                putchar('\n'); 
            }
            break;
        }
    }

    free(line);
    return 0;
}
