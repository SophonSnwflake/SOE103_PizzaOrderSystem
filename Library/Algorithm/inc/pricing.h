/** @file pricing.h
 * @brief Price calculation with amount-limit checks.
 */
#ifndef SOE_PRICING_H
#define SOE_PRICING_H

#include "pizza_config.h"

/* prices contains crust, size and topping prices, all in cents.
   Return 1 after filling unitPrice and subtotal. Return 0 on invalid input
   or an amount over the limit, leaving both output values unchanged. */
int Pricing_CalculateItem(const int prices[3], int quantity, int *unitPrice, int *subtotal);

#endif
