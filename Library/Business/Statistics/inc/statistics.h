/**
 * @file statistics.h
 * @brief Sales summary data and date-range queries.
 */
#ifndef SOE_STATISTICS_H
#define SOE_STATISTICS_H

#include "model.h"

/* One result contains the total sales and the quantity for each topping ID. */
typedef struct {
    int order_count, pizzas, sold_by_option[MAX_OPTIONS];
    long long revenue;
} SalesSummary;

/* An empty start date selects all orders. Otherwise both dates are included.
   Invalid query parameters return an empty summary. The database is unchanged. */
SalesSummary Statistics_SummarizeSales(const Database *db, const char *start, const char *end);

#endif
