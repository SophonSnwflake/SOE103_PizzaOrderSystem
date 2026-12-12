/**
 * @file menu_ui.c
 * @brief Terminal display and management of menu options.
 */
#include "menu_ui.h"
#include "menu.h"
#include "utils.h"
#include <stdio.h>

/* Show only the options that can currently be ordered. */
void MenuUi_ShowCategory(const Database *db, int kind)
{
    int i;
    printf("\n%s:\n", Menu_GetCategoryName(kind));
    for (i = 0; i < db->option_count; i++) {
        const MenuOption *option = &db->options[i];
        if (option->active && option->kind == kind) {
            printf("%d | %s | ", option->id, option->name);
            Output_PrintMoney(option->price);
            puts("");
        }
    }
}

/* Show every on-sale option, grouped by category. */
void MenuUi_Show(const Database *db)
{
    int kind;
    puts("Price per pizza = crust + size + topping (currency units).");
    for (kind = 1; kind <= 3; kind++) {
        MenuUi_ShowCategory(db, kind);
    }
}

/* Read and validate the editable fields of one menu option. */
static int readOptionDetails(MenuOption *option)
{
    char name[TEXT_LEN];
    int price;
    if (!Input_ReadName("Name: ", name)) {
        return 0;
    }
    price = Input_ReadMoney("Price component: ", 0);
    if (price < 0) {
        return 0;
    }
    if (Menu_UpdateOption(option, name, price)) {
        return 1;
    }
    puts("Menu option unchanged.");
    return 0;
}

/* Append a new option after checking capacity and reading its fields. */
static const char *addMenuOption(Database *db)
{
    MenuOption option = {0};
    if (db->option_count == MAX_OPTIONS) {
        puts("Menu capacity reached.");
        return NULL;
    }
    option.kind = Input_ReadInt("Kind (1 crust, 2 size, 3 topping): ", 1, 3);
    if (option.kind < 0) {
        return NULL;
    }
    if (!readOptionDetails(&option)) {
        return NULL;
    }
    if (!Menu_AddOption(db, option.kind, option.name, option.price)) {
        return NULL;
    }
    return "Menu updated.";
}

/* Hide an option from ordering while keeping one active choice per category. */
static const char *takeOffSale(Database *db, MenuOption *option)
{
    if (!option->active) {
        puts("Option already off sale.");
        return NULL;
    }
    if (!Menu_CanTakeOffSale(db, option)) {
        puts("Keep at least one option in each category.");
        return NULL;
    }
    if (Input_ReadInt("Take off sale? 1 Yes, 0 No: ", 0, 1) != 1) {
        return NULL;
    }
    Menu_SetAvailability(db, option->id, 0);
    return "Option taken off sale.";
}

/* Restore an off-sale option after confirmation. */
static const char *putOnSale(Database *db, MenuOption *option)
{
    if (option->active) {
        puts("Option already on sale.");
        return NULL;
    }
    if (Input_ReadInt("Put on sale? 1 Yes, 0 No: ", 0, 1) != 1) {
        return NULL;
    }
    Menu_SetAvailability(db, option->id, 1);
    return "Option put on sale.";
}

/* Show the menu and stage one add, edit, or availability change. */
const char *MenuUi_Manage(Database *db)
{
    int action, id, i;
    MenuOption *option;
    MenuUi_Show(db);
    puts("All menu options (including off-sale):");
    for (i = 0; i < db->option_count; i++) {
        const char *saleStatus;
        if (db->options[i].active) {
            saleStatus = "on sale";
        } else {
            saleStatus = "off sale";
        }
        printf("%d | %s | %s\n", db->options[i].id, db->options[i].name,
            saleStatus);
    }
    puts("1 Add option  2 Edit name/price  3 Take off sale  4 Put on sale  0 Back");
    action = Input_ReadInt("> ", 0, 4);
    if (action <= 0) {
        return NULL;
    }
    if (action == 1) {
        return addMenuOption(db);
    }
    id = Input_ReadInt("Option ID: ", 1, MAX_OPTIONS);
    if (id < 0) {
        return NULL;
    }
    if (id > db->option_count) {
        puts("Option not found.");
        return NULL;
    }
    option = &db->options[id - 1];
    if (action == 2) {
        if (readOptionDetails(option)) {
            return "Menu updated.";
        }
        return NULL;
    }
    if (action == 3) {
        return takeOffSale(db, option);
    }
    return putOnSale(db, option);
}
