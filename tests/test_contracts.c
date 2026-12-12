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
    assert(!Validation_IsNameValid(NULL) && !Validation_IsNameValid(" \t") && !Validation_IsNameValid(too_long));
    assert(Validation_IsNameValid("Alice") && Validation_IsNameValid("Alice Smith"));
    assert(!Validation_IsPasswordValid(NULL) && !Validation_IsPasswordValid("") && !Validation_IsPasswordValid(too_long));
    assert(Validation_IsPasswordValid("demo-password"));
    assert(Validation_IsPhoneValid("+1234567") && Validation_IsPhoneValid("123456789012345"));
    assert(!Validation_IsPhoneValid("123456") && !Validation_IsPhoneValid("1234567890123456"));
    assert(!Validation_IsPhoneValid("+123x567") && !Validation_IsPhoneValid(NULL));
    assert(Validation_IsDateValid("2024-02-29") && !Validation_IsDateValid("2025-02-29"));
    assert(!Validation_IsDateValid(NULL) && !Validation_IsDateValid("0000-01-01"));
    assert(!Pricing_CalculateItem(NULL, 1, &unit, &total));
    assert(!Pricing_CalculateItem(prices, 1, NULL, &total));
    assert(!Pricing_CalculateItem(prices, 1, &unit, NULL));
    assert(unit == -7 && total == -9);
    assert(Pricing_CalculateItem(prices, 2, &unit, &total));
    assert(unit == 3100 && total == 6200);
    Defaults_Init(&db);
    assert(Storage_IsDatabaseValid(&db));
    summary = Statistics_SummarizeSales(&db, "2025-02-30", "2025-03-01");
    assert(summary.order_count == 0 && summary.revenue == 0);
    summary = Statistics_SummarizeSales(&db, NULL, "");
    assert(summary.order_count == 0);
    summary = Statistics_SummarizeSales(NULL, "", "");
    assert(summary.order_count == 0);
    puts("Shared validation, pricing and statistics contract tests passed.");
    return 0;
}
