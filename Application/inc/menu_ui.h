#ifndef SOE103_MENU_UI_H
#define SOE103_MENU_UI_H
#include "model.h"
void show_menu_category(const Database *db, int kind);
void show_menu(const Database *db);
const char *manage_menu(Database *db);
#endif
