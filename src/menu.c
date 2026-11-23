#include "pizza.h"
#include <stdio.h>
#include <string.h>

void defaults(Database *db) {
    const char *names[] = {"Thin and Crispy", "Hand Tossed", "10 inch", "12 inch",
        "14 inch", "16 inch", "Supreme", "Hawaiian", "Margherita", "BBQ Chicken"};
    const int prices[] = {0, 200, 2000, 2500, 3000, 3500, 800, 600, 400, 800};
    int i;
    memset(db, 0, sizeof *db);
    db->version = 2;
    db->option_count = 10;
    for (i = 0; i < 10; ++i) {
        MenuOption *o = &db->options[i];
        o->id = i + 1; o->active = 1;
        o->kind = i < 2 ? 1 : (i < 6 ? 2 : 3);
        o->price = prices[i];
        strcpy(o->name, names[i]);
    }
}
void show_menu(const Database *db) {
    const char *kinds[] = {"", "Crust", "Size", "Topping"};
    int kind, i;
    puts("Price per pizza = crust + size + topping (currency units).");
    for (kind = 1; kind <= 3; ++kind) {
        printf("\n%s:\n", kinds[kind]);
        for (i = 0; i < db->option_count; ++i) {
            const MenuOption *o = &db->options[i];
            if (o->active && o->kind == kind) {
                printf("%d | %s | ", o->id, o->name);
                print_money(o->price); puts("");
            }
        }
    }
}
void manage_menu(Database *db) {
    int action, id, i, count = 0;
    MenuOption option = {0}, *old;
    show_menu(db);
    puts("All menu options (including off-sale):");
    for (i = 0; i < db->option_count; ++i)
        printf("%d | %s | %s\n", db->options[i].id, db->options[i].name,
            db->options[i].active ? "on sale" : "off sale");
    puts("1 Add option  2 Edit name/price  3 Take off sale  4 Put on sale  0 Back");
    action = read_int("> ", 0, 4);
    if (action <= 0) return;
    if (action == 1) {
        if (db->option_count == MAX_OPTIONS) { puts("Menu capacity reached."); return; }
        option.id = db->option_count + 1;
        option.active = 1;
        option.kind = read_int("Kind (1 crust, 2 size, 3 topping): ", 1, 3);
        if (option.kind < 0) return;
    } else {
        id = read_int("Option ID: ", 1, MAX_OPTIONS);
        if (id < 0) return;
        if (id > db->option_count) {
            puts("Option not found."); return;
        }
        old = &db->options[id - 1];
        if (action == 4) {
            if (old->active) { puts("Option already on sale."); return; }
            if (read_int("Put on sale? 1 Yes, 0 No: ", 0, 1) != 1) return;
            old->active = 1; puts("Option put on sale."); return;
        }
        if (action == 3) {
            if (!old->active) { puts("Option already off sale."); return; }
            for (i = 0; i < db->option_count; ++i)
                if (db->options[i].active && db->options[i].kind == old->kind) ++count;
            if (count <= 1) { puts("Keep at least one option in each category."); return; }
            if (read_int("Take off sale? 1 Yes, 0 No: ", 0, 1) != 1) return;
            old->active = 0; puts("Option taken off sale."); return;
        }
        option = *old;
    }
    if (!read_text("Name: ", option.name, TEXT_LEN)) return;
    option.price = read_money("Price component: ", 0);
    if (option.price < 0) return;
    db->options[option.id - 1] = option;
    if (action == 1) ++db->option_count;
    puts("Menu updated.");
}
