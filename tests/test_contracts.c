#include "validation.h"
#include "pricing.h"
#include "statistics.h"
#include "defaults.h"
#include "storage.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    static Database db;
    SalesSummary summary;
    int prices[3] = {0, 2500, 600};
    int unit = -7, total = -9;
    char too_long[TEXT_LEN + 1];
    memset(too_long, 'x', sizeof too_long - 1);
    too_long[sizeof too_long - 1] = '\0';
    assert(!name_valid(NULL) && !name_valid(" \t") && !name_valid(too_long));
    assert(name_valid("Alice") && name_valid("Alice Smith"));
    assert(!password_valid(NULL) && !password_valid("") && !password_valid(too_long));
    assert(password_valid("demo-password"));
    assert(phone_valid("+1234567") && phone_valid("123456789012345"));
    assert(!phone_valid("123456") && !phone_valid("1234567890123456"));
    assert(!phone_valid("+123x567") && !phone_valid(NULL));
    assert(date_valid("2024-02-29") && !date_valid("2025-02-29"));
    assert(!date_valid(NULL) && !date_valid("0000-01-01"));
    assert(!price_item(NULL, 1, &unit, &total));
    assert(!price_item(prices, 1, NULL, &total));
    assert(!price_item(prices, 1, &unit, NULL));
    assert(unit == -7 && total == -9);
    assert(price_item(prices, 2, &unit, &total));
    assert(unit == 3100 && total == 6200);
    defaults(&db);
    assert(database_valid(&db));
    summary = summarize_sales(&db, "2025-02-30", "2025-03-01");
    assert(summary.order_count == 0 && summary.revenue == 0);
    summary = summarize_sales(&db, NULL, "");
    assert(summary.order_count == 0);
    summary = summarize_sales(NULL, "", "");
    assert(summary.order_count == 0);
    puts("Shared validation, pricing and statistics contract tests passed.");
    return 0;
}
