/**
 * @file storage.c
 * @brief Read the database and keep the previous saved file as a backup.
 */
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
    int id;
    int customer_id;
    int quantity;
    int unit_price;
    int total;
    int option_ids[3];
    char choices[3][TEXT_LEN];
    char created[TEXT_LEN];
} LegacyOrder;
typedef struct {
    unsigned int version;
    int customer_count;
    int option_count;
    int order_count;
    Customer customers[MAX_CUSTOMERS];
    MenuOption options[MAX_OPTIONS];
    LegacyOrder orders[MAX_ORDERS];
} LegacyDatabase;

static int isTextValid(const char *s)
{
    int i;

    if (s[0] == '\0') {
        return 0;
    }
    /* A damaged file might contain a name with no ending '\0'. */
    for (i = 1; i < TEXT_LEN; i++) {
        if (s[i] == '\0') {
            return 1;
        }
    }
    return 0;
}

static int digit(char c)
{
    return c >= '0' && c <= '9';
}

/* Check the complete "YYYY-MM-DD HH:MM:SS" order timestamp. */
static int isCreatedTimeValid(const char *text)
{
    char date[11];
    int hour;
    int minute;
    int second;

    if (!isTextValid(text)) {
        return 0;
    }
    if (strlen(text) != 19) {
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
    hour = (text[11] - '0') * 10 + (text[12] - '0');
    minute = (text[14] - '0') * 10 + (text[15] - '0');
    second = (text[17] - '0') * 10 + (text[18] - '0');
    if (hour > 23) {
        return 0;
    }
    if (minute > 59 || second > 59) {
        return 0;
    }
    memcpy(date, text, 10);
    date[10] = '\0';
    return Validation_IsDateValid(date);
}

/* Check every stored record before accepting the database. */
int Storage_IsDatabaseValid(const Database *db)
{
    int i;
    int j;
    int k;
    int categories[4] = {0};

    /* Check counts before using them as array limits. */
    if (db->version != 2) {
        return 0;
    }
    if (db->customer_count < 0 || db->customer_count > MAX_CUSTOMERS) {
        return 0;
    }
    if (db->option_count < 0 || db->option_count > MAX_OPTIONS) {
        return 0;
    }
    if (db->order_count < 0 || db->order_count > MAX_ORDERS) {
        return 0;
    }

    for (i = 0; i < db->customer_count; ++i) {
        const Customer *customer = &db->customers[i];
        if (customer->id != i + 1001) {
            return 0;
        }
        if (customer->active != 0 && customer->active != 1) {
            return 0;
        }
        if (customer->balance < 0 || customer->balance > MONEY_LIMIT) {
            return 0;
        }
        if (!isTextValid(customer->name) || !isTextValid(customer->phone) ||
            !isTextValid(customer->password)) {
            return 0;
        }
    }

    for (i = 0; i < db->option_count; ++i) {
        const MenuOption *record = &db->options[i];
        if (record->id != i + 1) {
            return 0;
        }
        if (record->kind < 1 || record->kind > 3) {
            return 0;
        }
        if (record->active != 0 && record->active != 1) {
            return 0;
        }
        if (record->price < 0 || record->price > MONEY_LIMIT) {
            return 0;
        }
        if (!isTextValid(record->name)) {
            return 0;
        }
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
        if (record->id != i + 1) {
            return 0;
        }
        if (record->customer_id < 1001 ||
            record->customer_id >= db->customer_count + 1001) {
            return 0;
        }
        if (record->item_count < 1 || record->item_count > MAX_ITEMS) {
            return 0;
        }
        if (record->status < 0 || record->status > 2) {
            return 0;
        }
        if (!isCreatedTimeValid(record->created)) {
            return 0;
        }

        for (j = 0; j < record->item_count; ++j) {
            const OrderItem *item = &record->items[j];
            if (item->quantity < 1 || item->quantity > MAX_QUANTITY) {
                return 0;
            }
            if (item->unit_price < 0) {
                return 0;
            }
            /* Check the limit before multiplying, so the int cannot overflow. */
            if (item->unit_price > MONEY_LIMIT / item->quantity) {
                return 0;
            }
            if (item->total != item->unit_price * item->quantity) {
                return 0;
            }
            if (item->total > MONEY_LIMIT - total) {
                return 0;
            }
            total += item->total;
            for (k = 0; k < 3; ++k) {
                int id = item->option_ids[k];
                if (id < 1 || id > db->option_count) {
                    return 0;
                }
                if (db->options[id - 1].kind != k + 1) {
                    return 0;
                }
                if (!isTextValid(item->choices[k])) {
                    return 0;
                }
            }
        }
        if (record->total != total) {
            return 0;
        }
    }
    return 1;
}

/* Convert a version 1 database into the version 2 layout. */
static int migrateLegacyDatabase(const LegacyDatabase *old, Database *db)
{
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
    return Storage_IsDatabaseValid(db);
}

/* Read and validate a database file, or create the default menu if it is absent. */
int Storage_Load(Database *db, const char *path)
{
    static Database candidate;
    static LegacyDatabase legacy;
    char magic[8];
    int ok = 0;
    int upgraded = 0;
    FILE *file = fopen(path, "rb");
    if (!file) {
        if (errno == ENOENT) {
            Defaults_Init(db);
            return 1;
        }
        perror("Cannot open database");
        return 0;
    }
    if (fread(magic, 1, 8, file) == 8) {
        if (memcmp(magic, "PIZZADB2", 8) == 0) {
            ok = fread(&candidate, sizeof candidate, 1, file) == 1;
        } else if (memcmp(magic, "PIZZADB1", 8) == 0) {
            if (fread(&legacy, sizeof legacy, 1, file) == 1) {
                ok = migrateLegacyDatabase(&legacy, &candidate);
            }
            upgraded = ok;
        }
    }
    if (ok) {
        if (fgetc(file) != EOF) {
            ok = 0;
        } else if (ferror(file)) {
            ok = 0;
        } else {
            ok = Storage_IsDatabaseValid(&candidate);
        }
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
static int replaceFile(const char *source, const char *target)
{
#ifdef _WIN32
    return MoveFileExA(source, target, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(source, target) == 0;
#endif
}
/* Copy a file to a temporary path. Do not replace the database or backup yet. */
static int copyToTemporaryFile(const char *path, const char *temporary, int *present)
{
    unsigned char buffer[8192];
    size_t n;
    int ok = 1;
    FILE *source;
    FILE *target;

    source = fopen(path, "rb");
    *present = 0;
    if (!source) {
        return errno == ENOENT;
    }
    target = fopen(temporary, "wb");
    if (!target) {
        fclose(source);
        return 0;
    }
    n = fread(buffer, 1, sizeof buffer, source);
    while (n > 0) {
        if (fwrite(buffer, 1, n, target) != n) {
            ok = 0;
            break;
        }
        n = fread(buffer, 1, sizeof buffer, source);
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
int Storage_Save(const Database *db, const char *path)
{
    char temporary[1024];
    char backup[1024];
    char backupTemp[1024];
    char rollback[1024];
    int ok;
    int hasPrimary = 0;
    int hasBackup = 0;
    int backupPublished = 0;
    int keepRecoveryFile = 0;
    struct stat info;
    FILE *file;
    if (!Storage_IsDatabaseValid(db)) {
        fputs("Refusing invalid database.\n", stderr);
        return 0;
    }
    if (strlen(path) > sizeof temporary - sizeof ".bak.rollback") {
        return 0;
    }
    snprintf(temporary, sizeof temporary, "%s.tmp", path);
    snprintf(backup, sizeof backup, "%s.bak", path);
    snprintf(backupTemp, sizeof backupTemp, "%s.bak.tmp", path);
    snprintf(rollback, sizeof rollback, "%s.bak.rollback", path);
    /* A previous recovery file may still be needed. Leave it for manual checking. */
    if (stat(rollback, &info) == 0 || errno != ENOENT) {
        fprintf(stderr, "Resolve existing backup recovery file before saving: %s\n", rollback);
        return 0;
    }
    /* Write the new file first. The live file is still untouched here. */
    file = fopen(temporary, "wb");
    if (!file) {
        perror("Cannot save database");
        return 0;
    }
    ok = 1;
    if (fwrite("PIZZADB2", 1, 8, file) != 8) {
        ok = 0;
    } else if (fwrite(db, sizeof *db, 1, file) != 1) {
        ok = 0;
    }
    if (fflush(file)) {
        ok = 0;
    }
    if (fclose(file)) {
        ok = 0;
    }
    if (ok) {
        ok = copyToTemporaryFile(path, backupTemp, &hasPrimary);
    }
    /* Keep the old backup until the new database has replaced the original. */
    if (ok && hasPrimary) {
        ok = copyToTemporaryFile(backup, rollback, &hasBackup);
    }
    if (ok && hasPrimary) {
        ok = replaceFile(backupTemp, backup);
        backupPublished = ok;
    }
    if (ok) {
        ok = replaceFile(temporary, path);
    }
    if (!ok && backupPublished) {
        int restored;

        /* Undo the backup change if the database could not be replaced. */
        if (hasBackup) {
            restored = replaceFile(rollback, backup);
        } else {
            restored = remove(backup) == 0;
        }
        if (!restored) {
            fprintf(stderr, "Backup rollback failed; check recovery files: %s and %s\n", rollback, backup);
            /* Keep the original backup on disk for manual recovery. */
            keepRecoveryFile = 1;
        }
    }
    if (hasBackup && !keepRecoveryFile) {
        remove(rollback);
    }
    if (hasPrimary) {
        remove(backupTemp);
    }
    if (!ok) {
        remove(temporary);
        fputs("Database save/backup failed.\n", stderr);
    }
    return ok;
}
