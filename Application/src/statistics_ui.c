/* Terminal reporting is separate from the sales aggregation library. */
#if defined(__MINGW32__) && !defined(__USE_MINGW_ANSI_STDIO)
#define __USE_MINGW_ANSI_STDIO 1
#endif
#include "statistics_ui.h"
#include "statistics.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>

void sales_statistics(const Database *db) {
    char start[TEXT_LEN] = "", end[TEXT_LEN] = "";
    SalesSummary summary;
    int i, mode;
    mode = read_int("Statistics: 1 All time, 2 Date range, 0 Back: ", 0, 2);
    if (mode <= 0) {
        return;
    }
    if (mode == 2) {
        if (!read_date("Start date (YYYY-MM-DD): ", start)) {
            return;
        }
        /* Keep asking until the end date is on or after the start date. */
        for (;;) {
            if (!read_date("End date (YYYY-MM-DD, inclusive): ", end)) {
                return;
            }
            if (strcmp(end, start) >= 0) {
                break;
            }
            puts("End date must be on or after start date.");
        }
        printf("Sales from %s through %s (local order date)\n", start, end);
    }
    summary = summarize_sales(db, start, end);
    printf("Paid orders: %d\nPizzas sold: %d\nRevenue: %lld.%02lld\n",
        summary.order_count, summary.pizzas, summary.revenue / 100, summary.revenue % 100);
    puts("Topping sales (includes off-sale options):");
    for (i = 0; i < db->option_count; ++i) {
        const MenuOption *option = &db->options[i];
        if (option->kind == 3) {
            printf("%d | %s | %d pizzas\n", option->id, option->name,
                   summary.sold_by_option[option->id - 1]);
        }
    }
}
