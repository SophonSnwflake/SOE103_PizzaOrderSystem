/* Default menu, on-sale display, and manager menu operations. */
#include "pizza.h"
#include <stdio.h>
#include <string.h>

/* Fill a new database with the initial menu and its starting prices. */
void defaults(Database *db) {
    const char *names[] = {"Thin and Crispy", "Hand Tossed", "10 inch", "12 inch",
        "14 inch", "16 inch", "Supreme", "Hawaiian", "Margherita", "BBQ Chicken"};
    const int prices[] = {0, 200, 2000, 2500, 3000, 3500, 800, 600, 400, 800};
    int i;
    memset(db, 0, sizeof *db);
    db->version = 2;
    db->option_count = 10;
    /* The first two options are crusts, the next four are sizes, the rest are toppings. */
    for (i = 0; i < 10; ++i) {
        MenuOption *option = &db->options[i];
        option->id = i + 1;
        option->active = 1;
        if (i < 2) {
            option->kind = 1;
        } else if (i < 6) {
            option->kind = 2;
        } else {
            option->kind = 3;
        }
        option->price = prices[i];
        strcpy(option->name, names[i]);
    }
}

/* Map the numeric kind to the label shown in prompts and summaries. */
const char *menu_category_name(int kind) {
    static const char *const names[] = {"", "Crust", "Size", "Topping"};
    return names[kind];
}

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

/* Change the name and price, but keep the ID used in earlier orders. */
int update_menu_option(MenuOption *option, const char *name, int price) {
    if (strcmp(option->name, name) == 0 && option->price == price) {
        return 0;
    }
    strcpy(option->name, name);
    option->price = price;
    return 1;
}

/* Look for another on-sale option in the same category. */
int menu_can_take_off_sale(const Database *db, const MenuOption *option) {
    int i;
    for (i = 0; i < db->option_count; ++i) {
        const MenuOption *other = &db->options[i];
        if (other->id != option->id && other->kind == option->kind && other->active) {
            return 1;
        }
    }
    return 0;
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
    /* New IDs follow the current number of options. */
    option.id = db->option_count + 1;
    option.active = 1;
    db->options[db->option_count++] = option;
    return "Menu updated.";
}

/* Hide an option from ordering while keeping one active choice per category. */
static const char *take_off_sale(const Database *db, MenuOption *option) {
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
    option->active = 0;
    return "Option taken off sale.";
}

/* Restore an off-sale option after confirmation. */
static const char *put_on_sale(MenuOption *option) {
    if (option->active) {
        puts("Option already on sale.");
        return NULL;
    }
    if (read_int("Put on sale? 1 Yes, 0 No: ", 0, 1) != 1) {
        return NULL;
    }
    option->active = 1;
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
    return put_on_sale(option);
}
