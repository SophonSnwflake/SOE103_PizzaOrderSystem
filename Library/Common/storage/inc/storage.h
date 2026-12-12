#ifndef SOE_STORAGE_H
#define SOE_STORAGE_H
#include "model.h"

/* Return 1 on success and 0 on failure. Loading also accepts a missing file. */
int Storage_Load(Database *db, const char *path);
int Storage_Save(const Database *db, const char *path);

/* Check the saved record counts and fields before using the database. */
int Storage_IsDatabaseValid(const Database *db);
#endif
