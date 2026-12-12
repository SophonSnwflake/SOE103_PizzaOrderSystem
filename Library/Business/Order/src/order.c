/* Order business rules: no terminal interaction and no persistence side effects. */
#include "order.h"
#include "pricing.h"
#include "validation.h"
#include <string.h>

static int bounded_text(const char *text) {
    int i;
    if (!text) return 0;
    for (i = 0; i < TEXT_LEN; ++i) {
        if (text[i] == '\0') return i > 0;
    }
    return 0;
}

static int item_valid(const OrderItem *item) {
    int kind;
    if (!item || item->quantity < 1 || item->quantity > MAX_QUANTITY ||
        item->unit_price < 0 || item->unit_price > MONEY_LIMIT / item->quantity ||
        item->total != item->unit_price * item->quantity) return 0;
    for (kind = 0; kind < 3; ++kind) {
        if (item->option_ids[kind] < 1 || item->option_ids[kind] > MAX_OPTIONS ||
            !bounded_text(item->choices[kind])) return 0;
    }
    return 1;
}

static int cart_valid(const Order *cart) {
    int i, total = 0;
    if (!cart || cart->id != 0 || cart->customer_id != 0 ||
        cart->item_count < 0 || cart->item_count > MAX_ITEMS) return 0;
    for (i = 0; i < cart->item_count; ++i) {
        if (!item_valid(&cart->items[i]) ||
            cart->items[i].total > MONEY_LIMIT - total) return 0;
        total += cart->items[i].total;
    }
    return cart->total == total;
}

static int timestamp_valid(const char *text) {
    char date[11];
    int i;
    if (!bounded_text(text) || strlen(text) != 19 || text[10] != ' ' ||
        text[13] != ':' || text[16] != ':') return 0;
    for (i = 11; i < 19; ++i) {
        if (i != 13 && i != 16 && (text[i] < '0' || text[i] > '9')) return 0;
    }
    if (text[11] > '2' || (text[11] == '2' && text[12] > '3') ||
        text[14] > '5' || text[17] > '5') return 0;
    memcpy(date, text, 10);
    date[10] = '\0';
    return date_valid(date);
}

const char *order_status_name(int status) {
    static const char *const names[] = {"Pending", "Preparing", "Completed"};
    return status >= 0 && status < 3 ? names[status] : "Unknown";
}

OrderResult order_build_item(const Database *db, const int option_ids[3],
                             int quantity, OrderItem *item) {
    OrderItem candidate = {0};
    int prices[3], kind;
    if (!db || !option_ids || !item || db->option_count < 0 ||
        db->option_count > MAX_OPTIONS || quantity < 1 || quantity > MAX_QUANTITY)
        return ORDER_INVALID;
    for (kind = 0; kind < 3; ++kind) {
        int id = option_ids[kind];
        const MenuOption *option;
        if (id < 1 || id > db->option_count) return ORDER_INVALID;
        option = &db->options[id - 1];
        if (option->id != id || !option->active || option->kind != kind + 1 ||
            !bounded_text(option->name) || option->price < 0) return ORDER_INVALID;
        prices[kind] = option->price;
        candidate.option_ids[kind] = id;
        strcpy(candidate.choices[kind], option->name);
    }
    candidate.quantity = quantity;
    if (!price_item(prices, quantity, &candidate.unit_price, &candidate.total))
        return ORDER_LIMIT_EXCEEDED;
    *item = candidate;
    return ORDER_OK;
}

OrderResult order_cart_add(Order *cart, const OrderItem *item) {
    if (!cart_valid(cart) || !item_valid(item)) return ORDER_INVALID;
    if (cart->item_count == MAX_ITEMS) return ORDER_CAPACITY_REACHED;
    if (item->total > MONEY_LIMIT - cart->total) return ORDER_LIMIT_EXCEEDED;
    cart->items[cart->item_count++] = *item;
    cart->total += item->total;
    return ORDER_OK;
}

int order_cart_remove(Order *cart, int index) {
    int i;
    if (!cart_valid(cart) || index < 0 || index >= cart->item_count) return 0;
    cart->total -= cart->items[index].total;
    for (i = index; i < cart->item_count - 1; ++i) cart->items[i] = cart->items[i + 1];
    --cart->item_count;
    memset(&cart->items[cart->item_count], 0, sizeof cart->items[0]);
    return 1;
}

int order_checkout(Database *db, int customer_id, const Order *cart,
                   const char *created, int *order_id) {
    Customer *customer = NULL;
    Order committed = {0};
    int i, kind;
    if (!db || !order_id || !cart_valid(cart) || cart->item_count == 0 ||
        !timestamp_valid(created) || db->customer_count < 0 ||
        db->customer_count > MAX_CUSTOMERS || db->order_count < 0 ||
        db->order_count >= MAX_ORDERS) return 0;
    for (i = 0; i < db->customer_count; ++i) {
        if (db->customers[i].id == customer_id && db->customers[i].active) {
            customer = &db->customers[i];
            break;
        }
    }
    if (!customer || customer->balance < cart->total || customer->balance > MONEY_LIMIT)
        return 0;
    /* Recheck current options and prices; callers cannot forge a cheaper row. */
    for (i = 0; i < cart->item_count; ++i) {
        OrderItem expected;
        const OrderItem *item = &cart->items[i];
        if (order_build_item(db, item->option_ids, item->quantity, &expected) != ORDER_OK ||
            expected.unit_price != item->unit_price || expected.total != item->total)
            return 0;
        for (kind = 0; kind < 3; ++kind)
            if (strcmp(expected.choices[kind], item->choices[kind]) != 0) return 0;
        committed.items[i] = *item;
    }
    committed.id = db->order_count + 1;
    committed.customer_id = customer_id;
    committed.item_count = cart->item_count;
    committed.total = cart->total;
    committed.status = 0;
    strcpy(committed.created, created);
    /* No failure points after this line: balance and order change together. */
    customer->balance -= committed.total;
    db->orders[db->order_count++] = committed;
    *order_id = committed.id;
    return 1;
}

const Order *order_find(const Database *db, int order_id) {
    if (!db || db->order_count < 0 || db->order_count > MAX_ORDERS ||
        order_id < 1 || order_id > db->order_count ||
        db->orders[order_id - 1].id != order_id) return NULL;
    return &db->orders[order_id - 1];
}

const Order *order_next_for_customer(const Database *db, int customer_id, int *cursor) {
    if (!db || !cursor || db->order_count < 0 || db->order_count > MAX_ORDERS ||
        *cursor < 0 || *cursor > db->order_count) return NULL;
    while (*cursor < db->order_count) {
        const Order *record = &db->orders[(*cursor)++];
        if (record->customer_id == customer_id) return record;
    }
    return NULL;
}

const Order *order_advance_status(Database *db, int order_id) {
    const Order *record = order_find(db, order_id);
    if (!record || record->status < 0 || record->status >= 2) return NULL;
    ++db->orders[order_id - 1].status;
    return &db->orders[order_id - 1];
}
