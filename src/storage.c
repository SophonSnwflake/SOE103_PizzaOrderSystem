#include "pizza.h"
#include <stdio.h>
#include <string.h>
#include <errno.h>
#ifdef _WIN32
#include <windows.h>
#endif

/* Exact v0.1 layout, retained only for checked migration. */
typedef struct {
    int id, customer_id, quantity, unit_price, total;
    int option_ids[3];
    char choices[3][TEXT_LEN], created[TEXT_LEN];
} LegacyOrder;
typedef struct {
    unsigned int version;
    int customer_count, option_count, order_count;
    Customer customers[MAX_CUSTOMERS];
    MenuOption options[MAX_OPTIONS];
    LegacyOrder orders[MAX_ORDERS];
} LegacyDatabase;

static int text_valid(const char *s) {
    return s[0] && memchr(s, '\0', TEXT_LEN) != NULL;
}
int database_valid(const Database *db) {
    int i, j, k, categories[4] = {0};
    if (db->version != 2 || db->customer_count < 0 || db->customer_count > MAX_CUSTOMERS ||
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
        int total = 0;
        char date[11];
        if (o->id != i + 1 || o->customer_id < 1001 ||
            o->customer_id >= db->customer_count + 1001 ||
            o->item_count < 1 || o->item_count > MAX_ITEMS ||
            o->status < 0 || o->status > 2 || !text_valid(o->created) ||
            strlen(o->created) != 19) return 0;
        memcpy(date, o->created, 10); date[10] = '\0';
        if (!date_valid(date)) return 0;
        for (j = 0; j < o->item_count; ++j) {
            const OrderItem *item = &o->items[j];
            if (item->quantity < 1 || item->quantity > MAX_QUANTITY || item->unit_price < 0 ||
                item->unit_price > MONEY_LIMIT / item->quantity ||
                item->total != item->unit_price * item->quantity ||
                item->total > MONEY_LIMIT - total) return 0;
            total += item->total;
            for (k = 0; k < 3; ++k) {
                int id = item->option_ids[k];
                if (id < 1 || id > db->option_count ||
                    db->options[id - 1].kind != k + 1 || !text_valid(item->choices[k])) return 0;
            }
        }
        if (o->total != total) return 0;
    }
    return 1;
}
static int migrate(const LegacyDatabase *old, Database *db) {
    int i;
    if (old->version != 1 || old->order_count < 0 || old->order_count > MAX_ORDERS) return 0;
    memset(db, 0, sizeof *db);
    db->version = 2;
    db->customer_count = old->customer_count;
    db->option_count = old->option_count;
    db->order_count = old->order_count;
    memcpy(db->customers, old->customers, sizeof db->customers);
    memcpy(db->options, old->options, sizeof db->options);
    for (i = 0; i < old->order_count; ++i) {
        const LegacyOrder *source = &old->orders[i];
        Order *o = &db->orders[i];
        OrderItem *item = &o->items[0];
        o->id = source->id; o->customer_id = source->customer_id;
        o->item_count = 1; o->total = source->total;
        o->status = 2; /* Old orders had no kitchen tracking: historical completed orders. */
        memcpy(o->created, source->created, TEXT_LEN);
        item->quantity = source->quantity; item->unit_price = source->unit_price;
        item->total = source->total;
        memcpy(item->option_ids, source->option_ids, sizeof item->option_ids);
        memcpy(item->choices, source->choices, sizeof item->choices);
    }
    return database_valid(db);
}
int storage_load(Database *db, const char *path) {
    static Database candidate;
    static LegacyDatabase legacy;
    char magic[8];
    int ok = 0, upgraded = 0;
    FILE *file = fopen(path, "rb");
    if (!file) {
        if (errno == ENOENT) { defaults(db); return 1; }
        perror("Cannot open database"); return 0;
    }
    if (fread(magic, 1, 8, file) == 8) {
        if (!memcmp(magic, "PIZZADB2", 8))
            ok = fread(&candidate, sizeof candidate, 1, file) == 1;
        else if (!memcmp(magic, "PIZZADB1", 8)) {
            ok = fread(&legacy, sizeof legacy, 1, file) == 1 && migrate(&legacy, &candidate);
            upgraded = ok;
        }
    }
    if (ok) ok = fgetc(file) == EOF && !ferror(file) && database_valid(&candidate);
    if (fclose(file)) ok = 0;
    if (!ok) { fputs("Invalid/incompatible database; original file preserved.\n", stderr); return 0; }
    *db = candidate;
    if (upgraded) puts("Loaded v1 database; next successful change saves v2 and backs up v1.");
    return 1;
}
static int replace_file(const char *source, const char *target) {
#ifdef _WIN32
    return MoveFileExA(source, target, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(source, target) == 0;
#endif
}
static int copy_backup(const char *path, const char *backup, const char *temporary) {
    unsigned char buffer[8192];
    size_t n;
    int ok = 1;
    FILE *source = fopen(path, "rb"), *target;
    if (!source) return errno == ENOENT;
    target = fopen(temporary, "wb");
    if (!target) { fclose(source); return 0; }
    while ((n = fread(buffer, 1, sizeof buffer, source)) != 0) {
        if (fwrite(buffer, 1, n, target) != n) { ok = 0; break; }
    }
    if (ferror(source)) ok = 0;
    if (fclose(source)) ok = 0;
    if (fflush(target)) ok = 0;
    if (fclose(target)) ok = 0;
    if (ok) ok = replace_file(temporary, backup);
    if (!ok) remove(temporary);
    return ok;
}
int storage_save(const Database *db, const char *path) {
    char temporary[1024], backup[1024], backup_temp[1024];
    int ok;
    FILE *file;
    if (!database_valid(db)) { fputs("Refusing invalid database.\n", stderr); return 0; }
    if (strlen(path) > sizeof temporary - 10) return 0;
    snprintf(temporary, sizeof temporary, "%s.tmp", path);
    snprintf(backup, sizeof backup, "%s.bak", path);
    snprintf(backup_temp, sizeof backup_temp, "%s.bak.tmp", path);
    file = fopen(temporary, "wb");
    if (!file) { perror("Cannot save database"); return 0; }
    ok = fwrite("PIZZADB2", 1, 8, file) == 8 && fwrite(db, sizeof *db, 1, file) == 1;
    if (fflush(file)) ok = 0;
    if (fclose(file)) ok = 0;
    /* Do not overwrite the original if creating its previous-version backup fails. */
    if (ok) ok = copy_backup(path, backup, backup_temp);
    if (ok) ok = replace_file(temporary, path);
    if (!ok) { remove(temporary); fputs("Database save/backup failed.\n", stderr); }
    return ok;
}
