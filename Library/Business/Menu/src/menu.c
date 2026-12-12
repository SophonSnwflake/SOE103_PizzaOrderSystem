/* Catalog business rules. IDs remain stable when records are renamed or hidden. */
#include "menu.h"
#include "validation.h"
#include <string.h>

const char *menu_category_name(int kind) {
    static const char *const names[] = {"", "Crust", "Size", "Topping"};
    return kind >= 1 && kind <= 3 ? names[kind] : "";
}

MenuOption *menu_find_option(Database *db, int id) {
    if (!db || db->option_count < 0 || db->option_count > MAX_OPTIONS ||
        id < 1 || id > db->option_count || db->options[id - 1].id != id) {
        return NULL;
    }
    return &db->options[id - 1];
}

int update_menu_option(MenuOption *option, const char *name, int price) {
    if (!option || !name_valid(name) || price < 0 || price > MONEY_LIMIT) {
        return 0;
    }
    if (strcmp(option->name, name) == 0 && option->price == price) {
        return 0;
    }
    strcpy(option->name, name);
    option->price = price;
    return 1;
}

int menu_can_take_off_sale(const Database *db, const MenuOption *option) {
    int i;
    if (!db || !option || db->option_count < 0 || db->option_count > MAX_OPTIONS ||
        option->kind < 1 || option->kind > 3) {
        return 0;
    }
    for (i = 0; i < db->option_count; ++i) {
        const MenuOption *other = &db->options[i];
        if (other->id != option->id && other->kind == option->kind && other->active) {
            return 1;
        }
    }
    return 0;
}

int menu_add_option(Database *db, int kind, const char *name, int price) {
    MenuOption option = {0};
    if (!db || db->option_count < 0 || db->option_count >= MAX_OPTIONS ||
        kind < 1 || kind > 3 || !name_valid(name) || price < 0 || price > MONEY_LIMIT) {
        return 0;
    }
    option.id = db->option_count + 1;
    option.active = 1;
    option.kind = kind;
    option.price = price;
    strcpy(option.name, name);
    db->options[db->option_count++] = option;
    return option.id;
}

int menu_set_availability(Database *db, int id, int active) {
    MenuOption *option = menu_find_option(db, id);
    if (!option || (active != 0 && active != 1) || option->active == active ||
        (!active && !menu_can_take_off_sale(db, option))) {
        return 0;
    }
    option->active = active;
    return 1;
}
