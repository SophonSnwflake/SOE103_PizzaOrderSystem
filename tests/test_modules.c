/* Direct unit tests for pricing, sales, customer, and menu rules. */
#include "account.h"
#include "menu.h"
#include "pricing.h"
#include "statistics.h"
#include "defaults.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

/* Check normal totals, quantity bounds, and money-limit overflow. */
static void test_pricing(void) {
    int prices[3] = {0, 2500, 600};
    int unit, subtotal;
    assert(Pricing_CalculateItem(prices, 2, &unit, &subtotal));
    assert(unit == 3100 && subtotal == 6200);
    assert(!Pricing_CalculateItem(prices, 0, &unit, &subtotal));
    assert(!Pricing_CalculateItem(prices, MAX_QUANTITY + 1, &unit, &subtotal));

    prices[1] = MONEY_LIMIT / MAX_QUANTITY;
    prices[2] = 0;
    assert(Pricing_CalculateItem(prices, MAX_QUANTITY, &unit, &subtotal));
    assert(subtotal == MONEY_LIMIT);
    ++prices[1];
    assert(!Pricing_CalculateItem(prices, MAX_QUANTITY, &unit, &subtotal));
    prices[1] = INT_MAX;
    assert(!Pricing_CalculateItem(prices, 1, &unit, &subtotal));
    prices[1] = -1;
    assert(!Pricing_CalculateItem(prices, 1, &unit, &subtotal));
}

/* Check all-time, one-day, and empty date ranges. */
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

    summary = Statistics_SummarizeSales(&db, "", "");
    assert(summary.order_count == 2 && summary.pizzas == 6 && summary.revenue == 16600);
    assert(summary.sold_by_option[8] == 4 && summary.sold_by_option[9] == 2);
    summary = Statistics_SummarizeSales(&db, "2026-11-30", "2026-11-30");
    assert(summary.order_count == 1 && summary.pizzas == 3 && summary.revenue == 8300);
    assert(summary.sold_by_option[8] == 2 && summary.sold_by_option[9] == 1);
    summary = Statistics_SummarizeSales(&db, "2026-12-01", "2026-12-02");
    assert(summary.order_count == 0 && summary.pizzas == 0 && summary.revenue == 0);
    assert(summary.sold_by_option[8] == 0 && summary.sold_by_option[9] == 0);
}

/* Check profile updates and removal eligibility. */
static void test_customer_rules(void) {
    Customer customer = {0};
    customer.id = 1001;
    customer.active = 1;
    customer.balance = 2500;
    strcpy(customer.password, "test-password");

    assert(Account_UpdateProfile(&customer, "Alice", "12345678"));
    assert(!Account_UpdateProfile(&customer, "Alice", "12345678"));
    assert(!strcmp(customer.name, "Alice") && !strcmp(customer.phone, "12345678"));
    assert(customer.id == 1001 && customer.balance == 2500);
    assert(!strcmp(customer.password, "test-password"));
    assert(!Account_CanRemove(&customer));
    customer.balance = 0;
    assert(Account_CanRemove(&customer));
    customer.active = 0;
    assert(!Account_CanRemove(&customer));
}

/* Check option updates and the last-on-sale rule. */
static void test_menu_rules(void) {
    static Database db;
    MenuOption *first = &db.options[0];

    Defaults_Init(&db);
    assert(Menu_UpdateOption(first, "Crispy", 150));
    assert(!Menu_UpdateOption(first, "Crispy", 150));
    assert(first->id == 1 && first->kind == 1 && first->active);
    assert(!strcmp(first->name, "Crispy") && first->price == 150);
    assert(Menu_CanTakeOffSale(&db, first));

    /* Options from other categories cannot replace the last active crust. */
    db.options[1].active = 0;
    assert(!Menu_CanTakeOffSale(&db, first));
}

/* Run all module test groups. */
int main(void) {
    test_pricing();
    test_sales();
    test_customer_rules();
    test_menu_rules();
    puts("Pricing, sales, customer and menu module tests passed.");
    return 0;
}
