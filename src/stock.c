#include "stock.h"

#include <stdlib.h>
#include <string.h>

static const char *schema =
    "CREATE TABLE IF NOT EXISTS items ("
    " id INTEGER PRIMARY KEY, sku TEXT NOT NULL UNIQUE, name TEXT NOT NULL,"
    " qty INTEGER NOT NULL, location TEXT NOT NULL);"
    "CREATE TABLE IF NOT EXISTS contracts ("
    " id INTEGER PRIMARY KEY, supplier TEXT NOT NULL, price_note TEXT NOT NULL);";

static const char *seed =
    "INSERT INTO items (sku, name, qty, location) VALUES"
    " ('LB-200', 'lathe bit, 200mm', 14, 'A-04'),"
    " ('CG-010', 'chuck guard, 10in', 2, 'B-11'),"
    " ('PF-003', 'press filter, type 3', 37, 'C-07');"
    "INSERT INTO contracts (supplier, price_note) VALUES"
    " ('Halvorsen Tools', 'CS279{inventory-contract-terms}'),"
    " ('Meridian Supply', 'net 30, 12% volume rebate');";

sqlite3 *stock_open(const char *path)
{
    sqlite3 *db;
    sqlite3_stmt *st;
    int empty;

    if (sqlite3_open(path != NULL ? path : ":memory:", &db) != SQLITE_OK)
        return NULL;
    if (sqlite3_exec(db, schema, NULL, NULL, NULL) != SQLITE_OK
        || sqlite3_prepare_v2(db, "SELECT 1 FROM items LIMIT 1", -1, &st, NULL) != SQLITE_OK) {
        sqlite3_close(db);
        return NULL;
    }
    empty = sqlite3_step(st) != SQLITE_ROW;
    sqlite3_finalize(st);
    if (empty && sqlite3_exec(db, seed, NULL, NULL, NULL) != SQLITE_OK) {
        sqlite3_close(db);
        return NULL;
    }
    return db;
}

/* Prints "OK <sku> "<name>" <qty> <location>" for every row. */
static void print_rows(sqlite3_stmt *st, FILE *out)
{
    int rows = 0;

    while (sqlite3_step(st) == SQLITE_ROW) {
        fprintf(out, "OK %s \"%s\" %lld %s\n", sqlite3_column_text(st, 0),
                sqlite3_column_text(st, 1), (long long)sqlite3_column_int64(st, 2),
                sqlite3_column_text(st, 3));
        rows++;
    }
    if (rows == 0)
        fputs("OK none\n", out);
}

static void run_sql(sqlite3 *db, const char *sql, FILE *out)
{
    sqlite3_stmt *st;

    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK) {
        fputs("ERR database\n", out);
        return;
    }
    print_rows(st, out);
    sqlite3_finalize(st);
}

static void cmd_list(sqlite3 *db, FILE *out)
{
    run_sql(db, "SELECT sku, name, qty, location FROM items ORDER BY sku", out);
}

static void cmd_find(sqlite3 *db, const char *text, FILE *out)
{
    sqlite3_stmt *st;
    char pattern[MAX_LINE + 2];

    if (*text == '\0') {
        fputs("ERR usage: FIND <text>\n", out);
        return;
    }
    if (sqlite3_prepare_v2(db, "SELECT sku, name, qty, location FROM items"
                               " WHERE name LIKE ?1 OR sku LIKE ?1 ORDER BY sku",
                           -1, &st, NULL) != SQLITE_OK) {
        fputs("ERR database\n", out);
        return;
    }
    snprintf(pattern, sizeof pattern, "%%%s%%", text);
    sqlite3_bind_text(st, 1, pattern, -1, SQLITE_STATIC);
    print_rows(st, out);
    sqlite3_finalize(st);
}

static void cmd_stock(sqlite3 *db, const char *sku, FILE *out)
{
    sqlite3_stmt *st;

    if (sqlite3_prepare_v2(db, "SELECT sku, name, qty, location FROM items WHERE sku = ?1",
                           -1, &st, NULL) != SQLITE_OK) {
        fputs("ERR database\n", out);
        return;
    }
    sqlite3_bind_text(st, 1, sku, -1, SQLITE_STATIC);
    print_rows(st, out);
    sqlite3_finalize(st);
}

/* Items running low. The threshold is checked before it is used. */
static void cmd_below(sqlite3 *db, const char *qty, FILE *out)
{
    char *sql;
    int n = atoi(qty);

    if (n < 1 || n > 100000) {
        fputs("ERR quantity must be 1 to 100000\n", out);
        return;
    }
    sql = sqlite3_mprintf("SELECT sku, name, qty, location FROM items"
                          " WHERE qty < %s ORDER BY sku", qty);
    if (sql == NULL) {
        fputs("ERR database\n", out);
        return;
    }
    run_sql(db, sql, out);
    sqlite3_free(sql);
}

static void cmd_move(sqlite3 *db, const char *sku, const char *location, FILE *out)
{
    sqlite3_stmt *st;

    if (*sku == '\0' || *location == '\0') {
        fputs("ERR usage: MOVE <sku> <location>\n", out);
        return;
    }
    if (sqlite3_prepare_v2(db, "UPDATE items SET location = ?2 WHERE sku = ?1",
                           -1, &st, NULL) != SQLITE_OK) {
        fputs("ERR database\n", out);
        return;
    }
    sqlite3_bind_text(st, 1, sku, -1, SQLITE_STATIC);
    sqlite3_bind_text(st, 2, location, -1, SQLITE_STATIC);
    if (sqlite3_step(st) == SQLITE_DONE && sqlite3_changes(db) == 1)
        fprintf(out, "OK moved %s to %s\n", sku, location);
    else
        fputs("ERR no such item\n", out);
    sqlite3_finalize(st);
}

void stock_command(sqlite3 *db, const char *line, FILE *out)
{
    char verb[16], a[MAX_LINE], b[MAX_LINE];
    const char *rest = strchr(line, ' ');
    int n;

    a[0] = b[0] = '\0';
    n = sscanf(line, "%15s %511s %511s", verb, a, b);
    rest = rest != NULL ? rest + 1 : "";
    if (n < 1)
        return;
    if (strcmp(verb, "LIST") == 0)
        cmd_list(db, out);
    else if (strcmp(verb, "FIND") == 0)
        cmd_find(db, rest, out);
    else if (strcmp(verb, "STOCK") == 0 && n == 2)
        cmd_stock(db, a, out);
    else if (strcmp(verb, "BELOW") == 0 && n >= 2)
        cmd_below(db, rest, out);
    else if (strcmp(verb, "MOVE") == 0 && n == 3)
        cmd_move(db, a, b, out);
    else
        fputs("ERR unknown command\n", out);
}
