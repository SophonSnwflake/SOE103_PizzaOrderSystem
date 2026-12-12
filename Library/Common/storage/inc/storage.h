#ifndef SOE_STORAGE_H
#define SOE_STORAGE_H
#include "model.h"
int storage_load(Database *db, const char *path);
int storage_save(const Database *db, const char *path);
int database_valid(const Database *db);
#endif
