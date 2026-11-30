#include "pizza.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static void test_pricing(void) {
    int prices[3] = {0, 2500, 600};
    int unit, subtotal;
    assert(price_item(prices, 2, &unit, &subtotal));
    assert(unit == 3100 && subtotal == 6200);
    assert(!price_item(prices, 0, &unit, &subtotal));
    assert(!price_item(prices, MAX_QUANTITY + 1, &unit, &subtotal));

    prices[1] = MONEY_LIMIT / MAX_QUANTITY;
    prices[2] = 0;
    assert(price_item(prices, MAX_QUANTITY, &unit, &subtotal));
    assert(subtotal == MONEY_LIMIT);
    ++prices[1];
    assert(!price_item(prices, MAX_QUANTITY, &unit, &subtotal));
    prices[1] = INT_MAX;
    assert(!price_item(prices, 1, &unit, &subtotal));
    prices[1] = -1;
    assert(!price_item(prices, 1, &unit, &subtotal));
}

static void test_sales(void) {
    static Database db;
    SalesSummary summary;
    Order *first = &db.orders[0], *second = &db.orders[1];

    strcpy(first->created, "2026-11-29 23:59:59");
    first->item_count = 2;
    first->total = 8300;
    first->items[0].option_ids[2] = 9;
    first->items[0].quantity = 2;
    first->items[1].option_ids[2] = 10;
    first->items[1].quantity = 1;
    *second = *first;
    strcpy(second->created, "2026-11-30 00:00:00");
    db.order_count = 2;

    summary = summarize_sales(&db, "", "");
    assert(summary.order_count == 2 && summary.pizzas == 6 && summary.revenue == 16600);
    assert(summary.sold_by_option[8] == 4 && summary.sold_by_option[9] == 2);
    summary = summarize_sales(&db, "2026-11-30", "2026-11-30");
    assert(summary.order_count == 1 && summary.pizzas == 3 && summary.revenue == 8300);
    assert(summary.sold_by_option[8] == 2 && summary.sold_by_option[9] == 1);
    summary = summarize_sales(&db, "2026-12-01", "2026-12-02");
    assert(summary.order_count == 0 && summary.pizzas == 0 && summary.revenue == 0);
    assert(summary.sold_by_option[8] == 0 && summary.sold_by_option[9] == 0);
}

int main(void) {
    test_pricing();
    test_sales();
    puts("Pricing and sales module tests passed.");
    return 0;
}
