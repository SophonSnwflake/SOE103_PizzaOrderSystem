#include "pizza.h"

int price_item(const int prices[3], int quantity, int *unit_price, int *subtotal) {
    int unit = 0;
    int i;

    if (quantity < 1 || quantity > MAX_QUANTITY) {
        return 0;
    }
    for (i = 0; i < 3; ++i) {
        if (prices[i] < 0 || prices[i] > MONEY_LIMIT - unit) {
            return 0;
        }
        unit += prices[i];
    }
    if (unit > MONEY_LIMIT / quantity) {
        return 0;
    }
    *unit_price = unit;
    *subtotal = unit * quantity;
    return 1;
}
