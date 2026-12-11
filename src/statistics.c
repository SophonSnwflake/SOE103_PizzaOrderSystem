/* Sales aggregation and date-range reporting. */
/* Older MinGW needs this setting to print long long amounts with %lld. */
#if defined(__MINGW32__) && !defined(__USE_MINGW_ANSI_STDIO)
#define __USE_MINGW_ANSI_STDIO 1
#endif

#include "pizza.h"
#include <stdio.h>
#include <string.h>

/* An empty start date selects every order; otherwise compare the date part only. */
static int in_range(const Order *order, const char *start, const char *end) {
    if (start[0] == '\0') {
        return 1;
    }
    if (strncmp(order->created, start, 10) < 0) {
        return 0;
    }
    if (strncmp(order->created, end, 10) > 0) {
        return 0;
    }
    return 1;
}

/* Traverse each selected order and its rows once, accumulating totals and topping counts. */
SalesSummary summarize_sales(const Database *db, const char *start, const char *end) {
    SalesSummary summary = {0};
    int i, j;
    for (i = 0; i < db->order_count; ++i) {
        const Order *order = &db->orders[i];
        if (!in_range(order, start, end)) {
            continue;
        }
        ++summary.order_count;
        summary.revenue += order->total;
        for (j = 0; j < order->item_count; ++j) {
            const OrderItem *item = &order->items[j];
            /* The third option ID is the topping; use its ID as the sales index. */
            int topping_id = item->option_ids[2];
            summary.sold_by_option[topping_id - 1] += item->quantity;
            summary.pizzas += item->quantity;
        }
    }
    return summary;
}

/* Ask for all-time or date-range statistics and print the aggregate result. */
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
