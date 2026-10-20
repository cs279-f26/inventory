#ifndef INVENTORY_STOCK_H
#define INVENTORY_STOCK_H

#include <sqlite3.h>
#include <stdio.h>

#define MAX_LINE 512

sqlite3 *stock_open(const char *path);
void stock_command(sqlite3 *db, const char *line, FILE *out);

#endif
