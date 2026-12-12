/**
 * @file menu_ui.h
 * @brief Menu terminal entry points.
 */
#ifndef SOE103_MENU_UI_H
#define SOE103_MENU_UI_H

#include "model.h"

/* Show the current choices and read the manager's menu operations. */
void MenuUi_ShowCategory(const Database *db, int kind);
void MenuUi_Show(const Database *db);

/* main.c saves the change before displaying the returned success message. */
const char *MenuUi_Manage(Database *db);

#endif
