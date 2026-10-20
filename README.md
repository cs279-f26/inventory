# inventory

Stock lookup for the warehouse floor terminals. One process serves one
terminal; commands arrive one per line. Floor staff may see what is in stock
and where it is, and may record movements; purchase prices and supplier
contracts are not theirs to see.

```
$ ./inventory --db stock.db
inventory ready
FIND lathe
OK LB-200 "lathe bit, 200mm" 14 A-04
BELOW 5
OK CG-010 "chuck guard, 10in" 2 B-11
MOVE CG-010 C-02
OK moved CG-010 to C-02
```

## Commands

| Command | Effect |
|---|---|
| `LIST` | every item, by SKU |
| `FIND <text>` | items whose name or SKU contains the text |
| `STOCK <sku>` | the quantity and location of one item |
| `BELOW <qty>` | items with fewer than `<qty>` in stock (1 to 100000) |
| `MOVE <sku> <location>` | records a move |
| `QUIT` | ends the session |

Without `--db` the database is in memory. A new database is seeded with a
few items and the supplier contract table used by the purchasing team.

## Building

Needs SQLite 3 (`libsqlite3-dev` on Debian and Ubuntu). `make` builds
`./inventory`; `make test` runs the tests.
