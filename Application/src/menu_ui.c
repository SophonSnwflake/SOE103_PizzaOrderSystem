/* Terminal display and management of the catalog. */
#include "menu_ui.h"
#include "menu.h"
#include "utils.h"
#include <stdio.h>

/* Show only the options that can currently be ordered. */
void show_menu_category(const Database *db, int kind) {
    int i;
    printf("\n%s:\n", menu_category_name(kind));
    for (i = 0; i < db->option_count; ++i) {
        const MenuOption *option = &db->options[i];
        if (option->active && option->kind == kind) {
            printf("%d | %s | ", option->id, option->name);
            print_money(option->price);
            puts("");
        }
    }
}

/* Show every on-sale option, grouped by category. */
void show_menu(const Database *db) {
    int kind;
    puts("Price per pizza = crust + size + topping (currency units).");
    for (kind = 1; kind <= 3; kind++) {
        show_menu_category(db, kind);
    }
}

/* Read and validate the editable fields of one menu option. */
static int read_option_details(MenuOption *option) {
    char name[TEXT_LEN];
    int price;
    if (!read_name("Name: ", name)) {
        return 0;
    }
    price = read_money("Price component: ", 0);
    if (price < 0) {
        return 0;
    }
    if (update_menu_option(option, name, price)) {
        return 1;
    }
    puts("Menu option unchanged.");
    return 0;
}

/* Append a new option after checking capacity and reading its fields. */
static const char *add_menu_option(Database *db) {
    MenuOption option = {0};
    if (db->option_count == MAX_OPTIONS) {
        puts("Menu capacity reached.");
        return NULL;
    }
    option.kind = read_int("Kind (1 crust, 2 size, 3 topping): ", 1, 3);
    if (option.kind < 0 || !read_option_details(&option)) {
        return NULL;
    }
    if (!menu_add_option(db, option.kind, option.name, option.price)) {
        return NULL;
    }
    return "Menu updated.";
}

/* Hide an option from ordering while keeping one active choice per category. */
static const char *take_off_sale(Database *db, MenuOption *option) {
    if (!option->active) {
        puts("Option already off sale.");
        return NULL;
    }
    if (!menu_can_take_off_sale(db, option)) {
        puts("Keep at least one option in each category.");
        return NULL;
    }
    if (read_int("Take off sale? 1 Yes, 0 No: ", 0, 1) != 1) {
        return NULL;
    }
    (void)menu_set_availability(db, option->id, 0);
    return "Option taken off sale.";
}

/* Restore an off-sale option after confirmation. */
static const char *put_on_sale(Database *db, MenuOption *option) {
    if (option->active) {
        puts("Option already on sale.");
        return NULL;
    }
    if (read_int("Put on sale? 1 Yes, 0 No: ", 0, 1) != 1) {
        return NULL;
    }
    (void)menu_set_availability(db, option->id, 1);
    return "Option put on sale.";
}

/* Show the menu and stage one add, edit, or availability change. */
const char *manage_menu(Database *db) {
    int action, id, i;
    MenuOption *option;
    show_menu(db);
    puts("All menu options (including off-sale):");
    for (i = 0; i < db->option_count; ++i)
        printf("%d | %s | %s\n", db->options[i].id, db->options[i].name,
            db->options[i].active ? "on sale" : "off sale");
    puts("1 Add option  2 Edit name/price  3 Take off sale  4 Put on sale  0 Back");
    action = read_int("> ", 0, 4);
    if (action <= 0) {
        return NULL;
    }
    if (action == 1) {
        return add_menu_option(db);
    }
    id = read_int("Option ID: ", 1, MAX_OPTIONS);
    if (id < 0) {
        return NULL;
    }
    if (id > db->option_count) {
        puts("Option not found.");
        return NULL;
    }
    option = &db->options[id - 1];
    if (action == 2) {
        if (read_option_details(option)) {
            return "Menu updated.";
        }
        return NULL;
    }
    if (action == 3) {
        return take_off_sale(db, option);
    }
    return put_on_sale(db, option);
}
