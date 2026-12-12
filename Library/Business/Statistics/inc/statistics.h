#ifndef SOE_STATISTICS_H
#define SOE_STATISTICS_H
#include "model.h"
typedef struct {
    int order_count, pizzas, sold_by_option[MAX_OPTIONS];
    long long revenue;
} SalesSummary;
/* Read-only query. Empty start selects all orders; date bounds are inclusive.
   Invalid query parameters return an empty summary. */
SalesSummary summarize_sales(const Database *db, const char *start, const char *end);
#endif
