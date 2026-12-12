#ifndef SOE_PRICING_H
#define SOE_PRICING_H
#include "pizza_config.h"
/* Cents; returns 1 and fills outputs on success, otherwise leaves outputs alone. */
int price_item(const int prices[3], int quantity, int *unit_price, int *subtotal);
#endif
