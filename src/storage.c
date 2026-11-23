#include "pizza.h"
#include <stdio.h>
#include <string.h>
#include <errno.h>
#ifdef _WIN32
#include <windows.h>
#endif

static int text_valid(const char *s) {
    return s[0] && memchr(s, '\0', TEXT_LEN) != NULL;
}
int database_valid(const Database *db) {
    int i, j, categories[4] = {0};
    if (db->version != 1 || db->customer_count < 0 || db->customer_count > MAX_CUSTOMERS ||
        db->option_count < 0 || db->option_count > MAX_OPTIONS ||
        db->order_count < 0 || db->order_count > MAX_ORDERS) return 0;
    for (i = 0; i < db->customer_count; ++i) {
        const Customer *c = &db->customers[i];
        if (c->id != i + 1001 || (c->active != 0 && c->active != 1) ||
            c->balance < 0 || c->balance > MONEY_LIMIT || !text_valid(c->name) ||
            !text_valid(c->phone) || !text_valid(c->password)) return 0;
    }
    for (i = 0; i < db->option_count; ++i) {
        const MenuOption *o = &db->options[i];
        if (o->id != i + 1 || o->kind < 1 || o->kind > 3 ||
            (o->active != 0 && o->active != 1) || o->price < 0 ||
            o->price > MONEY_LIMIT || !text_valid(o->name)) return 0;
        if (o->active) ++categories[o->kind];
    }
    if (!categories[1] || !categories[2] || !categories[3]) return 0;
    for (i = 0; i < db->order_count; ++i) {
        const Order *o = &db->orders[i];
        if (o->id != i + 1 || o->customer_id < 1001 ||
            o->customer_id >= db->customer_count + 1001 || o->quantity < 1 ||
            o->quantity > 20 || o->unit_price < 0 ||
            o->unit_price > MONEY_LIMIT / o->quantity ||
            o->total != o->unit_price * o->quantity || !text_valid(o->created)) return 0;
        for (j = 0; j < 3; ++j) {
            int id = o->option_ids[j];
            if (id < 1 || id > db->option_count ||
                db->options[id - 1].kind != j + 1 || !text_valid(o->choices[j])) return 0;
        }
    }
    return 1;
}
int storage_load(Database *db, const char *path) {
    static Database candidate;
    char magic[8];
    int ok;
    FILE *file = fopen(path, "rb");
    if (!file) {
        if (errno == ENOENT) { defaults(db); return 1; }
        perror("Cannot open database"); return 0;
    }
    ok = fread(magic, 1, 8, file) == 8 && !memcmp(magic, "PIZZADB1", 8) &&
        fread(&candidate, sizeof candidate, 1, file) == 1;
    if (ok) ok = fgetc(file) == EOF && !ferror(file) && database_valid(&candidate);
    if (fclose(file)) ok = 0;
    if (!ok) { fputs("Invalid/incompatible database; original file preserved.\n", stderr); return 0; }
    *db = candidate;
    return 1;
}
int storage_save(const Database *db, const char *path) {
    char temporary[1024];
    int ok, n;
    FILE *file;
    if (!database_valid(db)) { fputs("Refusing invalid database.\n", stderr); return 0; }
    n = snprintf(temporary, sizeof temporary, "%s.tmp", path);
    if (n < 0 || n >= (int)sizeof temporary) return 0;
    file = fopen(temporary, "wb");
    if (!file) { perror("Cannot save database"); return 0; }
    ok = fwrite("PIZZADB1", 1, 8, file) == 8 && fwrite(db, sizeof *db, 1, file) == 1;
    if (fflush(file)) ok = 0;
    if (fclose(file)) ok = 0;
    /* Replace one complete snapshot, keeping balance and orders consistent. */
    if (ok) {
#ifdef _WIN32
        ok = MoveFileExA(temporary, path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
        ok = rename(temporary, path) == 0;
#endif
    }
    if (!ok) { remove(temporary); fputs("Database save failed.\n", stderr); }
    return ok;
}
