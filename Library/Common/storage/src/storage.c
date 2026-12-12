/* Database validation, binary load/save, migration, and backup recovery. */
#include "storage.h"
#include "defaults.h"
#include "validation.h"
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <windows.h>
#endif

/* Keep the old file layout here so version 1 databases can still be read. */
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

static int digit(char c) {
    return c >= '0' && c <= '9';
}

/* Check the complete "YYYY-MM-DD HH:MM:SS" order timestamp. */
static int created_valid(const char *text) {
    char date[11];
    if (!text_valid(text) || strlen(text) != 19) {
        return 0;
    }
    if (text[10] != ' ' || text[13] != ':' || text[16] != ':') {
        return 0;
    }
    if (!digit(text[11]) || !digit(text[12]) ||
        !digit(text[14]) || !digit(text[15]) ||
        !digit(text[17]) || !digit(text[18])) {
        return 0;
    }
    if (text[11] > '2' || (text[11] == '2' && text[12] > '3')) {
        return 0;
    }
    if (text[14] > '5' || text[17] > '5') {
        return 0;
    }
    memcpy(date, text, 10);
    date[10] = '\0';
    return date_valid(date);
}

/* Check every stored record before accepting the database. */
int database_valid(const Database *db) {
    int i, j, k, categories[4] = {0};
    if (db->version != 2 || db->customer_count < 0 || db->customer_count > MAX_CUSTOMERS ||
        db->option_count < 0 || db->option_count > MAX_OPTIONS ||
        db->order_count < 0 || db->order_count > MAX_ORDERS) return 0;
    for (i = 0; i < db->customer_count; ++i) {
        const Customer *customer = &db->customers[i];
        if (customer->id != i + 1001 || (customer->active != 0 && customer->active != 1) ||
            customer->balance < 0 || customer->balance > MONEY_LIMIT || !text_valid(customer->name) ||
            !text_valid(customer->phone) || !text_valid(customer->password)) return 0;
    }
    for (i = 0; i < db->option_count; ++i) {
        const MenuOption *record = &db->options[i];
        if (record->id != i + 1 || record->kind < 1 || record->kind > 3 ||
            (record->active != 0 && record->active != 1) || record->price < 0 ||
            record->price > MONEY_LIMIT || !text_valid(record->name)) return 0;
        if (record->active) {
            ++categories[record->kind];
        }
    }
    if (!categories[1] || !categories[2] || !categories[3]) {
        return 0;
    }
    for (i = 0; i < db->order_count; ++i) {
        const Order *record = &db->orders[i];
        int total = 0;
        if (record->id != i + 1 || record->customer_id < 1001 ||
            record->customer_id >= db->customer_count + 1001 ||
            record->item_count < 1 || record->item_count > MAX_ITEMS ||
            record->status < 0 || record->status > 2 ||
            !created_valid(record->created)) return 0;
        for (j = 0; j < record->item_count; ++j) {
            const OrderItem *item = &record->items[j];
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
        if (record->total != total) {
            return 0;
        }
    }
    return 1;
}

/* Convert a version 1 database into the version 2 layout. */
static int migrate(const LegacyDatabase *old, Database *db) {
    int i;
    if (old->version != 1 || old->order_count < 0 || old->order_count > MAX_ORDERS) {
        return 0;
    }
    memset(db, 0, sizeof *db);
    db->version = 2;
    db->customer_count = old->customer_count;
    db->option_count = old->option_count;
    db->order_count = old->order_count;
    memcpy(db->customers, old->customers, sizeof db->customers);
    memcpy(db->options, old->options, sizeof db->options);
    for (i = 0; i < old->order_count; ++i) {
        const LegacyOrder *source = &old->orders[i];
        Order *record = &db->orders[i];
        OrderItem *item = &record->items[0];
        record->id = source->id;
        record->customer_id = source->customer_id;
        record->item_count = 1;
        record->total = source->total;
        record->status = 2; /* The old version did not record preparation status. */
        memcpy(record->created, source->created, TEXT_LEN);
        item->quantity = source->quantity;
        item->unit_price = source->unit_price;
        item->total = source->total;
        memcpy(item->option_ids, source->option_ids, sizeof item->option_ids);
        memcpy(item->choices, source->choices, sizeof item->choices);
    }
    return database_valid(db);
}

/* Read and validate a database file, or create the default menu if it is absent. */
int storage_load(Database *db, const char *path) {
    static Database candidate;
    static LegacyDatabase legacy;
    char magic[8];
    int ok = 0, upgraded = 0;
    FILE *file = fopen(path, "rb");
    if (!file) {
        if (errno == ENOENT) {
            defaults(db);
            return 1;
        }
        perror("Cannot open database");
        return 0;
    }
    if (fread(magic, 1, 8, file) == 8) {
        if (!memcmp(magic, "PIZZADB2", 8))
            ok = fread(&candidate, sizeof candidate, 1, file) == 1;
        else if (!memcmp(magic, "PIZZADB1", 8)) {
            ok = fread(&legacy, sizeof legacy, 1, file) == 1 && migrate(&legacy, &candidate);
            upgraded = ok;
        }
    }
    if (ok) {
        ok = fgetc(file) == EOF && !ferror(file) && database_valid(&candidate);
    }
    if (fclose(file)) {
        ok = 0;
    }
    if (!ok) {
        fputs("Invalid/incompatible database; original file preserved.\n", stderr);
        return 0;
    }
    *db = candidate;
    if (upgraded) {
        puts("Loaded v1 database; next successful change saves v2 and backs up v1.");
    }
    return 1;
}

/* Replace the target with the source using the platform's rename operation. */
static int replace_file(const char *source, const char *target) {
#ifdef _WIN32
    return MoveFileExA(source, target, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(source, target) == 0;
#endif
}
/* Copy a file to a temporary path. Do not replace the database or backup yet. */
static int stage_copy(const char *path, const char *temporary, int *present) {
    unsigned char buffer[8192];
    size_t n;
    int ok = 1;
    FILE *source = fopen(path, "rb"), *target;
    *present = 0;
    if (!source) {
        return errno == ENOENT;
    }
    target = fopen(temporary, "wb");
    if (!target) {
        fclose(source);
        return 0;
    }
    while ((n = fread(buffer, 1, sizeof buffer, source)) != 0) {
        if (fwrite(buffer, 1, n, target) != n) {
            ok = 0;
            break;
        }
    }
    if (ferror(source)) {
        ok = 0;
    }
    if (fclose(source)) {
        ok = 0;
    }
    if (fflush(target)) {
        ok = 0;
    }
    if (fclose(target)) {
        ok = 0;
    }
    if (!ok) {
        remove(temporary);
    } else {
        *present = 1;
    }
    return ok;
}

/* Write a complete snapshot, keep the previous backup, and roll back on failure. */
int storage_save(const Database *db, const char *path) {
    char temporary[1024], backup[1024], backup_temp[1024], rollback[1024];
    int ok;
    int have_primary = 0;
    int have_backup = 0;
    int published_backup = 0;
    int keep_recovery_file = 0;
    struct stat info;
    FILE *file;
    if (!database_valid(db)) {
        fputs("Refusing invalid database.\n", stderr);
        return 0;
    }
    if (strlen(path) > sizeof temporary - sizeof ".bak.rollback") {
        return 0;
    }
    snprintf(temporary, sizeof temporary, "%s.tmp", path);
    snprintf(backup, sizeof backup, "%s.bak", path);
    snprintf(backup_temp, sizeof backup_temp, "%s.bak.tmp", path);
    snprintf(rollback, sizeof rollback, "%s.bak.rollback", path);
    /* A previous recovery file may still be needed. Leave it for manual checking. */
    if (stat(rollback, &info) == 0 || errno != ENOENT) {
        fprintf(stderr, "Resolve existing backup recovery file before saving: %s\n", rollback);
        return 0;
    }
    file = fopen(temporary, "wb");
    if (!file) {
        perror("Cannot save database");
        return 0;
    }
    ok = fwrite("PIZZADB2", 1, 8, file) == 8 && fwrite(db, sizeof *db, 1, file) == 1;
    if (fflush(file)) {
        ok = 0;
    }
    if (fclose(file)) {
        ok = 0;
    }
    if (ok) {
        ok = stage_copy(path, backup_temp, &have_primary);
    }
    /* Keep the old backup until the new database has replaced the original. */
    if (ok && have_primary) {
        ok = stage_copy(backup, rollback, &have_backup);
    }
    if (ok && have_primary) {
        ok = replace_file(backup_temp, backup);
        published_backup = ok;
    }
    if (ok) {
        ok = replace_file(temporary, path);
    }
    if (!ok && published_backup) {
        int restored;

        /* Undo the backup change if the database could not be replaced. */
        if (have_backup) {
            restored = replace_file(rollback, backup);
        } else {
            restored = remove(backup) == 0;
        }
        if (!restored) {
            fprintf(stderr, "Backup rollback failed; check recovery files: %s and %s\n", rollback, backup);
            /* Keep the original backup on disk for manual recovery. */
            keep_recovery_file = 1;
        }
    }
    if (have_backup && !keep_recovery_file) {
        remove(rollback);
    }
    if (have_primary) {
        remove(backup_temp);
    }
    if (!ok) {
        remove(temporary);
        fputs("Database save/backup failed.\n", stderr);
    }
    return ok;
}
