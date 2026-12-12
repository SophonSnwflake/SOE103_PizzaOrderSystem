/** @file pricing.c
 * @brief Integer-cent price calculations for one cart row.
 */
#include "pricing.h"
#include <stddef.h>

int Pricing_CalculateItem(const int prices[3], int quantity, int *unitPrice, int *subtotal)
{
    int pizzaPrice = 0;
    int component;

    if (prices == NULL) {
        return 0;
    }
    if (unitPrice == NULL) {
        return 0;
    }
    if (subtotal == NULL) {
        return 0;
    }
    if (quantity < 1 || quantity > MAX_QUANTITY) {
        return 0;
    }

    /* Add crust, size and topping, checking each addition before doing it. */
    for (component = 0; component < 3; component++) {
        if (prices[component] < 0 || prices[component] > MONEY_LIMIT - pizzaPrice) {
            return 0;
        }
        pizzaPrice = pizzaPrice + prices[component];
    }

    /* Quantity is positive here, so division safely checks the multiplication. */
    if (pizzaPrice > MONEY_LIMIT / quantity) {
        return 0;
    }

    /* Only fill the caller's outputs after every check has passed. */
    *unitPrice = pizzaPrice;
    *subtotal = pizzaPrice * quantity;
    return 1;
}
