/**
 * @file statistics.c
 * @brief Sales totals calculated from stored orders.
 */
#include "statistics.h"
#include "validation.h"
#include <string.h>

static int inRange(const Order *order, const char *start, const char *end)
{
    if (start[0] == '\0') {
        return 1;
    }
    /* The first ten characters hold YYYY-MM-DD; both end dates are included. */
    if (strncmp(order->created, start, 10) < 0) {
        return 0;
    }
    if (strncmp(order->created, end, 10) > 0) {
        return 0;
    }
    return 1;
}

SalesSummary Statistics_SummarizeSales(const Database *db, const char *start, const char *end)
{
    SalesSummary summary = {0};
    int i, j;

    if (db == NULL || start == NULL || end == NULL) {
        return summary;
    }
    if (db->order_count < 0 || db->order_count > MAX_ORDERS) {
        return summary;
    }
    /* An empty start date means all time, so the end date is unused. */
    if (start[0] != '\0') {
        if (!Validation_IsDateValid(start)) {
            return summary;
        }
        if (!Validation_IsDateValid(end)) {
            return summary;
        }
        if (strcmp(start, end) > 0) {
            return summary;
        }
    }

    for (i = 0; i < db->order_count; i++) {
        const Order *order = &db->orders[i];
        if (!inRange(order, start, end)) {
            continue;
        }
        if (order->item_count < 0 || order->item_count > MAX_ITEMS) {
            /* Do not return a partly counted result for an invalid record. */
            SalesSummary invalid = {0};
            return invalid;
        }

        summary.order_count += 1;
        summary.revenue += order->total;
        for (j = 0; j < order->item_count; j++) {
            const OrderItem *item = &order->items[j];
            int toppingId = item->option_ids[2];
            if (toppingId < 1 || toppingId > MAX_OPTIONS) {
                SalesSummary invalid = {0};
                return invalid;
            }
            /* A topping keeps its ID even if its name or sale status changes. */
            summary.sold_by_option[toppingId - 1] += item->quantity;
            summary.pizzas += item->quantity;
        }
    }
    return summary;
}
