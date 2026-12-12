#ifndef SOE103_MENU_H
#define SOE103_MENU_H
#include "model.h"

/* Query and mutation rules; no console or file operations.
   Mutations return 1 for a change and 0 for rejection/no change,
   except menu_add_option(), which returns the new option ID or 0. */
const char *menu_category_name(int kind);
MenuOption *menu_find_option(Database *db, int id);
int update_menu_option(MenuOption *option, const char *name, int price);
int menu_can_take_off_sale(const Database *db, const MenuOption *option);
int menu_add_option(Database *db, int kind, const char *name, int price);
int menu_set_availability(Database *db, int id, int active);
#endif
