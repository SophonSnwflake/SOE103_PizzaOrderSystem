/* Integer-cent pricing for one cart row. */
#include "pricing.h"

/* Add the three component prices, then multiply by quantity.
   Return 0 if a component or the final subtotal would exceed MONEY_LIMIT. */
int price_item(const int prices[3], int quantity, int *unit_price, int *subtotal) {
    int unit = 0;
    int i;

    /* Only 1-20 pizzas per row are allowed. */
    if (!prices || !unit_price || !subtotal || quantity < 1 || quantity > MAX_QUANTITY) {
        return 0;
    }
    /* Check each component before adding it to the unit price. */
    for (i = 0; i < 3; ++i) {
        if (prices[i] < 0 || prices[i] > MONEY_LIMIT - unit) {
            return 0;
        }
        unit += prices[i];
    }
    /* Check the unit price before multiplying by quantity. */
    if (unit > MONEY_LIMIT / quantity) {
        return 0;
    }
    *unit_price = unit;
    *subtotal = unit * quantity;
    return 1;
}
