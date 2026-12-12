#include "defaults.h"
#include <string.h>

void Defaults_Init(Database *db)
{
    const char *names[] = {"Thin and Crispy", "Hand Tossed", "10 inch", "12 inch",
        "14 inch", "16 inch", "Supreme", "Hawaiian", "Margherita", "BBQ Chicken"};
    /* Prices are in cents and match the names at the same array index. */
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
