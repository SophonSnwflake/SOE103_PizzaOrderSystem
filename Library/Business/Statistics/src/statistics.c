#include "statistics.h"
#include "validation.h"
#include <string.h>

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

SalesSummary summarize_sales(const Database *db, const char *start, const char *end) {
    SalesSummary summary = {0};
    int i, j;
    if (!db || !start || !end || db->order_count < 0 || db->order_count > MAX_ORDERS ||
        (start[0] && (!date_valid(start) || !date_valid(end) || strcmp(start, end) > 0))) {
        return summary;
    }
    for (i = 0; i < db->order_count; ++i) {
        const Order *order = &db->orders[i];
        if (!in_range(order, start, end)) {
            continue;
        }
        if (order->item_count < 0 || order->item_count > MAX_ITEMS) {
            SalesSummary invalid = {0};
            return invalid;
        }
        ++summary.order_count;
        summary.revenue += order->total;
        for (j = 0; j < order->item_count; ++j) {
            const OrderItem *item = &order->items[j];
            /* The third option ID is the topping; use its ID as the sales index. */
            int topping_id = item->option_ids[2];
            if (topping_id < 1 || topping_id > MAX_OPTIONS) {
                SalesSummary invalid = {0};
                return invalid;
            }
            summary.sold_by_option[topping_id - 1] += item->quantity;
            summary.pizzas += item->quantity;
        }
    }
    return summary;
}
