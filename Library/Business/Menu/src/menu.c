/**
 * @file menu.c
 * @brief Menu rules that preserve option IDs and available categories.
 */
#include "menu.h"
#include "validation.h"
#include <string.h>

const char *Menu_GetCategoryName(int kind)
{
    static const char *const names[] = {"", "Crust", "Size", "Topping"};

    if (kind < 1 || kind > 3) {
        return "";
    }
    return names[kind];
}

MenuOption *Menu_FindOption(Database *db, int id)
{
    if (db == NULL) {
        return NULL;
    }
    if (db->option_count < 0 || db->option_count > MAX_OPTIONS) {
        return NULL;
    }
    if (id < 1 || id > db->option_count) {
        return NULL;
    }
    /* IDs start at one, while array indexes start at zero. */
    if (db->options[id - 1].id != id) {
        return NULL;
    }
    return &db->options[id - 1];
}

int Menu_UpdateOption(MenuOption *option, const char *name, int price)
{
    if (option == NULL) {
        return 0;
    }
    if (!Validation_IsNameValid(name)) {
        return 0;
    }
    if (price < 0 || price > MONEY_LIMIT) {
        return 0;
    }
    if (strcmp(option->name, name) == 0 && option->price == price) {
        return 0;
    }

    strcpy(option->name, name);
    option->price = price;
    return 1;
}

int Menu_CanTakeOffSale(const Database *db, const MenuOption *option)
{
    int i;

    if (db == NULL || option == NULL) {
        return 0;
    }
    if (db->option_count < 0 || db->option_count > MAX_OPTIONS) {
        return 0;
    }
    if (option->kind < 1 || option->kind > 3) {
        return 0;
    }

    /* At least one other choice in this category must stay on sale. */
    for (i = 0; i < db->option_count; i++) {
        const MenuOption *other = &db->options[i];
        if (other->id == option->id) {
            continue;
        }
        if (other->kind != option->kind) {
            continue;
        }
        if (other->active) {
            return 1;
        }
    }
    return 0;
}

int Menu_AddOption(Database *db, int kind, const char *name, int price)
{
    MenuOption option = {0};

    if (db == NULL) {
        return 0;
    }
    if (db->option_count < 0 || db->option_count >= MAX_OPTIONS) {
        return 0;
    }
    if (kind < 1 || kind > 3) {
        return 0;
    }
    if (!Validation_IsNameValid(name)) {
        return 0;
    }
    if (price < 0 || price > MONEY_LIMIT) {
        return 0;
    }

    option.id = db->option_count + 1;
    option.active = 1;
    option.kind = kind;
    option.price = price;
    strcpy(option.name, name);

    db->options[db->option_count] = option;
    db->option_count += 1;
    return option.id;
}

int Menu_SetAvailability(Database *db, int id, int active)
{
    MenuOption *option;

    option = Menu_FindOption(db, id);
    if (option == NULL) {
        return 0;
    }
    if (active != 0 && active != 1) {
        return 0;
    }
    if (option->active == active) {
        return 0;
    }
    if (active == 0) {
        if (!Menu_CanTakeOffSale(db, option)) {
            return 0;
        }
    }

    option->active = active;
    return 1;
}
