#include "pizza.h"
#include <stdio.h>

void sales_statistics(const Database *db) {
    long long revenue = 0;
    int pizzas = 0, i, j;
    for (i = 0; i < db->order_count; ++i) {
        revenue += db->orders[i].total;
        pizzas += db->orders[i].quantity;
    }
    printf("Paid orders: %d\nPizzas sold: %d\nRevenue: %lld.%02lld\n",
        db->order_count, pizzas, revenue / 100, revenue % 100);
    puts("Topping sales (includes removed menu options):");
    for (i = 0; i < db->option_count; ++i) {
        int quantity = 0;
        if (db->options[i].kind != 3) continue;
        for (j = 0; j < db->order_count; ++j)
            if (db->orders[j].option_ids[2] == db->options[i].id)
                quantity += db->orders[j].quantity;
        printf("%d | %s | %d pizzas\n", db->options[i].id, db->options[i].name, quantity);
    }
}
