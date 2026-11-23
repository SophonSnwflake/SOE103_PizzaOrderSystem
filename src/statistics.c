#include "pizza.h"
#include <stdio.h>
#include <string.h>

static int in_range(const Order *o, const char *start, const char *end) {
    return !start[0] || (strncmp(o->created, start, 10) >= 0 && strncmp(o->created, end, 10) <= 0);
}
void sales_statistics(const Database *db) {
    char start[TEXT_LEN] = "", end[TEXT_LEN] = "";
    long long revenue = 0;
    int pizzas = 0, count = 0, i, j, k, mode;
    mode = read_int("Statistics: 1 All time, 2 Date range, 0 Back: ", 0, 2);
    if (mode <= 0) return;
    if (mode == 2) {
        if (!read_date("Start date (YYYY-MM-DD): ", start)) return;
        for (;;) {
            if (!read_date("End date (YYYY-MM-DD, inclusive): ", end)) return;
            if (strcmp(end, start) >= 0) break;
            puts("End date must be on or after start date.");
        }
        printf("Sales from %s through %s (local order date)\n", start, end);
    }
    for (i = 0; i < db->order_count; ++i) {
        const Order *o = &db->orders[i];
        if (!in_range(o, start, end)) continue;
        revenue += o->total;
        ++count;
        for (j = 0; j < o->item_count; ++j) pizzas += o->items[j].quantity;
    }
    printf("Paid orders: %d\nPizzas sold: %d\nRevenue: %lld.%02lld\n",
        count, pizzas, revenue / 100, revenue % 100);
    puts("Topping sales (includes off-sale options):");
    for (i = 0; i < db->option_count; ++i) {
        int quantity = 0;
        if (db->options[i].kind != 3) continue;
        for (j = 0; j < db->order_count; ++j) {
            const Order *o = &db->orders[j];
            if (!in_range(o, start, end)) continue;
            for (k = 0; k < o->item_count; ++k)
                if (o->items[k].option_ids[2] == db->options[i].id)
                    quantity += o->items[k].quantity;
        }
        printf("%d | %s | %d pizzas\n", db->options[i].id, db->options[i].name, quantity);
    }
}
