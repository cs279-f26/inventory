#include <stdio.h>
#include <string.h>

#include "stock.h"

int main(int argc, char **argv)
{
    const char *path = NULL;
    char line[MAX_LINE];
    sqlite3 *db;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--db") == 0 && i + 1 < argc)
            path = argv[++i];
        else {
            fputs("usage: inventory [--db <file>]\n", stderr);
            return 2;
        }
    }
    if ((db = stock_open(path)) == NULL) {
        fputs("inventory: cannot open the database\n", stderr);
        return 1;
    }
    setvbuf(stdout, NULL, _IOLBF, 0);
    puts("inventory ready");
    while (fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        stock_command(db, line, stdout);
    }
    sqlite3_close(db);
    return 0;
}
