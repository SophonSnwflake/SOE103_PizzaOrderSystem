/**
 * @file menu.h
 * @brief Menu operations and their return-value contracts.
 */
#ifndef SOE103_MENU_H
#define SOE103_MENU_H

#include "model.h"

/* These functions do not display menus or write files. */
/* An invalid category gives an empty name; an unknown option gives NULL. */
const char *Menu_GetCategoryName(int kind);
MenuOption *Menu_FindOption(Database *db, int id);

/* Updates return 1 for a change, or 0 for rejection/no change. */
int Menu_UpdateOption(MenuOption *option, const char *name, int price);
int Menu_SetAvailability(Database *db, int id, int active);

/* At least one other option in the same category must remain on sale. */
int Menu_CanTakeOffSale(const Database *db, const MenuOption *option);

/* Adding an option returns its new ID, or 0 if it cannot be added. */
int Menu_AddOption(Database *db, int kind, const char *name, int price);

#endif
