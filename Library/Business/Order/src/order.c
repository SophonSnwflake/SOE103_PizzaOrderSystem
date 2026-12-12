/** @file order.c
 * @brief Order checks, checkout and status changes.
 */
#include "order.h"
#include "pricing.h"
#include "validation.h"
#include <string.h>

/* A stored name must be nonempty and end within its fixed-size array. */
static int boundedText(const char *text)
{
    int position;

    if (text == NULL) {
        return 0;
    }
    for (position = 0; position < TEXT_LEN; position++) {
        if (text[position] == '\0') {
            if (position == 0) {
                return 0;
            }
            return 1;
        }
    }
    return 0;
}

static int itemValid(const OrderItem *item)
{
    int category;
    int expectedTotal;

    if (item == NULL) {
        return 0;
    }
    if (item->quantity < 1 || item->quantity > MAX_QUANTITY) {
        return 0;
    }
    if (item->unit_price < 0) {
        return 0;
    }
    /* Check the limit before multiplying, so the multiplication cannot overflow. */
    if (item->unit_price > MONEY_LIMIT / item->quantity) {
        return 0;
    }
    expectedTotal = item->unit_price * item->quantity;
    if (item->total != expectedTotal) {
        return 0;
    }

    for (category = 0; category < 3; category++) {
        if (item->option_ids[category] < 1 || item->option_ids[category] > MAX_OPTIONS) {
            return 0;
        }
        if (boundedText(item->choices[category]) == 0) {
            return 0;
        }
    }
    return 1;
}

static int cartValid(const Order *cart)
{
    int row;
    int calculatedTotal = 0;

    if (cart == NULL) {
        return 0;
    }
    /* Paid orders already have IDs and must not be edited as shopping carts. */
    if (cart->id != 0) {
        return 0;
    }
    if (cart->customer_id != 0) {
        return 0;
    }
    if (cart->item_count < 0 || cart->item_count > MAX_ITEMS) {
        return 0;
    }

    for (row = 0; row < cart->item_count; row++) {
        if (itemValid(&cart->items[row]) == 0) {
            return 0;
        }
        if (cart->items[row].total > MONEY_LIMIT - calculatedTotal) {
            return 0;
        }
        calculatedTotal = calculatedTotal + cart->items[row].total;
    }
    if (cart->total != calculatedTotal) {
        return 0;
    }
    return 1;
}

static int timestampValid(const char *text)
{
    char date[11];
    int position;

    if (boundedText(text) == 0) {
        return 0;
    }
    if (strlen(text) != 19) {
        return 0;
    }
    if (text[10] != ' ') {
        return 0;
    }
    if (text[13] != ':') {
        return 0;
    }
    if (text[16] != ':') {
        return 0;
    }

    /* The two colons are separators; all other characters in HH:MM:SS are digits. */
    for (position = 11; position < 19; position++) {
        if (position == 13) {
            continue;
        }
        if (position == 16) {
            continue;
        }
        if (text[position] < '0' || text[position] > '9') {
            return 0;
        }
    }
    if (text[11] > '2') {
        return 0;
    }
    if (text[11] == '2') {
        if (text[12] > '3') {
            return 0;
        }
    }
    if (text[14] > '5') {
        return 0;
    }
    if (text[17] > '5') {
        return 0;
    }

    memcpy(date, text, 10);
    date[10] = '\0';
    return Validation_IsDateValid(date);
}

const char *Order_GetStatusName(int status)
{
    static const char *const names[] = {"Pending", "Preparing", "Completed"};

    if (status < 0 || status >= 3) {
        return "Unknown";
    }
    return names[status];
}

OrderResult Order_BuildItem(const Database *db, const int optionIds[3],
                             int quantity, OrderItem *item)
{
    OrderItem newItem = {0};
    int prices[3];
    int category;

    if (db == NULL) {
        return ORDER_INVALID;
    }
    if (optionIds == NULL) {
        return ORDER_INVALID;
    }
    if (item == NULL) {
        return ORDER_INVALID;
    }
    if (db->option_count < 0 || db->option_count > MAX_OPTIONS) {
        return ORDER_INVALID;
    }
    if (quantity < 1 || quantity > MAX_QUANTITY) {
        return ORDER_INVALID;
    }

    for (category = 0; category < 3; category++) {
        int optionId = optionIds[category];
        const MenuOption *option;

        /* Validate the ID before using it to calculate an array index. */
        if (optionId < 1 || optionId > db->option_count) {
            return ORDER_INVALID;
        }
        option = &db->options[optionId - 1];
        if (option->id != optionId) {
            return ORDER_INVALID;
        }
        if (option->active == 0) {
            return ORDER_INVALID;
        }
        if (option->kind != category + 1) {
            return ORDER_INVALID;
        }
        if (boundedText(option->name) == 0) {
            return ORDER_INVALID;
        }
        if (option->price < 0) {
            return ORDER_INVALID;
        }

        prices[category] = option->price;
        newItem.option_ids[category] = optionId;
        strcpy(newItem.choices[category], option->name);
    }
    newItem.quantity = quantity;
    if (Pricing_CalculateItem(prices, quantity, &newItem.unit_price, &newItem.total) == 0) {
        return ORDER_LIMIT_EXCEEDED;
    }

    /* Failed checks leave the caller's item unchanged. */
    *item = newItem;
    return ORDER_OK;
}

OrderResult Order_AddCartItem(Order *cart, const OrderItem *item)
{
    if (cartValid(cart) == 0) {
        return ORDER_INVALID;
    }
    if (itemValid(item) == 0) {
        return ORDER_INVALID;
    }
    if (cart->item_count == MAX_ITEMS) {
        return ORDER_CAPACITY_REACHED;
    }
    if (item->total > MONEY_LIMIT - cart->total) {
        return ORDER_LIMIT_EXCEEDED;
    }

    cart->items[cart->item_count] = *item;
    cart->item_count = cart->item_count + 1;
    cart->total = cart->total + item->total;
    return ORDER_OK;
}

int Order_RemoveCartItem(Order *cart, int index)
{
    int row;

    if (cartValid(cart) == 0) {
        return 0;
    }
    if (index < 0 || index >= cart->item_count) {
        return 0;
    }

    cart->total = cart->total - cart->items[index].total;
    for (row = index; row < cart->item_count - 1; row++) {
        cart->items[row] = cart->items[row + 1];
    }
    cart->item_count = cart->item_count - 1;
    /* The unused last row must not retain a removed item in the saved snapshot. */
    memset(&cart->items[cart->item_count], 0, sizeof cart->items[0]);
    return 1;
}

int Order_Checkout(Database *db, int customerId, const Order *cart,
                   const char *created, int *orderId)
{
    Customer *customer = NULL;
    Order newOrder = {0};
    int customerIndex;
    int row;
    int category;

    if (db == NULL) {
        return 0;
    }
    if (orderId == NULL) {
        return 0;
    }
    if (cartValid(cart) == 0) {
        return 0;
    }
    if (cart->item_count == 0) {
        return 0;
    }
    if (timestampValid(created) == 0) {
        return 0;
    }
    if (db->customer_count < 0 || db->customer_count > MAX_CUSTOMERS) {
        return 0;
    }
    if (db->order_count < 0 || db->order_count >= MAX_ORDERS) {
        return 0;
    }

    for (customerIndex = 0; customerIndex < db->customer_count;
         customerIndex++) {
        if (db->customers[customerIndex].id != customerId) {
            continue;
        }
        if (db->customers[customerIndex].active == 0) {
            continue;
        }
        customer = &db->customers[customerIndex];
        break;
    }
    if (customer == NULL) {
        return 0;
    }
    if (customer->balance < cart->total || customer->balance > MONEY_LIMIT) {
        return 0;
    }

    /* Compare each row with the current menu before accepting its price and names. */
    for (row = 0; row < cart->item_count; row++) {
        OrderItem checkedItem;
        const OrderItem *cartItem = &cart->items[row];
        OrderResult result;

        result = Order_BuildItem(db, cartItem->option_ids,
                                  cartItem->quantity, &checkedItem);
        if (result != ORDER_OK) {
            return 0;
        }
        if (checkedItem.unit_price != cartItem->unit_price) {
            return 0;
        }
        if (checkedItem.total != cartItem->total) {
            return 0;
        }
        for (category = 0; category < 3; category++) {
            if (strcmp(checkedItem.choices[category], cartItem->choices[category]) != 0) {
                return 0;
            }
        }
        newOrder.items[row] = *cartItem;
    }

    newOrder.id = db->order_count + 1;
    newOrder.customer_id = customerId;
    newOrder.item_count = cart->item_count;
    newOrder.total = cart->total;
    newOrder.status = 0;
    strcpy(newOrder.created, created);

    /* All checks are complete. Change the balance and add the order together. */
    customer->balance = customer->balance - newOrder.total;
    db->orders[db->order_count] = newOrder;
    db->order_count = db->order_count + 1;
    *orderId = newOrder.id;
    return 1;
}

const Order *Order_Find(const Database *db, int orderId)
{
    if (db == NULL) {
        return NULL;
    }
    if (db->order_count < 0 || db->order_count > MAX_ORDERS) {
        return NULL;
    }
    if (orderId < 1 || orderId > db->order_count) {
        return NULL;
    }
    if (db->orders[orderId - 1].id != orderId) {
        return NULL;
    }
    return &db->orders[orderId - 1];
}

const Order *Order_FindNextForCustomer(const Database *db, int customerId, int *cursor)
{
    if (db == NULL) {
        return NULL;
    }
    if (cursor == NULL) {
        return NULL;
    }
    if (db->order_count < 0 || db->order_count > MAX_ORDERS) {
        return NULL;
    }
    if (*cursor < 0 || *cursor > db->order_count) {
        return NULL;
    }

    while (*cursor < db->order_count) {
        const Order *record = &db->orders[*cursor];
        /* Remember where the next call should continue looking. */
        *cursor = *cursor + 1;
        if (record->customer_id == customerId) {
            return record;
        }
    }
    return NULL;
}

const Order *Order_AdvanceStatus(Database *db, int orderId)
{
    const Order *record = Order_Find(db, orderId);

    if (record == NULL) {
        return NULL;
    }
    if (record->status < 0 || record->status >= 2) {
        return NULL;
    }
    db->orders[orderId - 1].status = db->orders[orderId - 1].status + 1;
    return &db->orders[orderId - 1];
}
