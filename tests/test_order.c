/* Business rules are testable without a terminal or database file. */
#include "order.h"
#include "defaults.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Database db, before;
static const int ids[3] = {1, 3, 9};
static const char *timestamp = "2026-12-13 12:34:56";

static void reset(void) {
    Defaults_Init(&db);
    db.customer_count = 1;
    db.customers[0].id = 1001;
    db.customers[0].active = 1;
    db.customers[0].balance = 10000;
    strcpy(db.customers[0].name, "Alice");
    strcpy(db.customers[0].phone, "13800138000");
    strcpy(db.customers[0].password, "secret");
}

static Order make_cart(void) {
    Order cart = {0};
    OrderItem item = {0};
    assert(Order_BuildItem(&db, ids, 2, &item) == ORDER_OK);
    assert(item.unit_price == 2400 && item.total == 4800);
    assert(Order_AddCartItem(&cart, &item) == ORDER_OK);
    return cart;
}

static void test_item_validation(void) {
    OrderItem item, original;
    int bad_ids[3] = {1, 3, 999};
    reset();
    memset(&item, 0x5a, sizeof item);
    original = item;
    assert(Order_BuildItem(&db, ids, 0, &item) == ORDER_INVALID);
    assert(Order_BuildItem(&db, ids, MAX_QUANTITY + 1, &item) == ORDER_INVALID);
    assert(Order_BuildItem(&db, bad_ids, 1, &item) == ORDER_INVALID);
    assert(Order_BuildItem(NULL, ids, 1, &item) == ORDER_INVALID);
    assert(Order_BuildItem(&db, NULL, 1, &item) == ORDER_INVALID);
    assert(Order_BuildItem(&db, ids, 1, NULL) == ORDER_INVALID);
    db.options[0].active = 0;
    assert(Order_BuildItem(&db, ids, 1, &item) == ORDER_INVALID);
    db.options[0].active = 1;
    db.options[0].price = MONEY_LIMIT;
    assert(Order_BuildItem(&db, ids, 1, &item) == ORDER_LIMIT_EXCEEDED);
    assert(memcmp(&item, &original, sizeof item) == 0);
}

static void test_cart_limits_and_removal(void) {
    Order cart = {0}, saved;
    OrderItem item;
    int i;
    reset();
    assert(Order_BuildItem(&db, ids, 1, &item) == ORDER_OK);
    for (i = 0; i < MAX_ITEMS; ++i) assert(Order_AddCartItem(&cart, &item) == ORDER_OK);
    saved = cart;
    cart.id = 1;
    assert(!Order_RemoveCartItem(&cart, 0));
    assert(Order_AddCartItem(&cart, &item) == ORDER_INVALID);
    cart = saved;
    assert(Order_AddCartItem(&cart, &item) == ORDER_CAPACITY_REACHED);
    assert(memcmp(&cart, &saved, sizeof cart) == 0);
    assert(!Order_RemoveCartItem(&cart, -1));
    assert(!Order_RemoveCartItem(&cart, MAX_ITEMS));
    assert(memcmp(&cart, &saved, sizeof cart) == 0);
    assert(Order_RemoveCartItem(&cart, 0));
    assert(cart.item_count == MAX_ITEMS - 1);
    memset(&cart, 0, sizeof cart);
    db.options[0].price = MONEY_LIMIT / 2;
    db.options[2].price = 0;
    db.options[8].price = 0;
    assert(Order_BuildItem(&db, ids, 1, &item) == ORDER_OK);
    assert(Order_AddCartItem(&cart, &item) == ORDER_OK);
    assert(Order_AddCartItem(&cart, &item) == ORDER_OK);
    saved = cart;
    assert(Order_AddCartItem(&cart, &item) == ORDER_LIMIT_EXCEEDED);
    assert(memcmp(&cart, &saved, sizeof cart) == 0);
    assert(Order_RemoveCartItem(&cart, 1));
    assert(Order_RemoveCartItem(&cart, 0));
    assert(cart.item_count == 0 && cart.total == 0);
    assert(!Order_RemoveCartItem(&cart, 0));
}

static void test_checkout_is_atomic(void) {
    Order cart;
    int id = 99;
    reset();
    cart = make_cart();
    db.customers[0].balance = 4799;
    before = db;
    assert(!Order_Checkout(&db, 1001, &cart, timestamp, &id));
    assert(memcmp(&db, &before, sizeof db) == 0 && id == 99);
    db.customers[0].balance = 10000;
    before = db;
    assert(!Order_Checkout(&db, 1001, &cart, "2026-12-13 24:00:00", &id));
    assert(!Order_Checkout(&db, 1001, &cart, "2026-12-13 12:60:00", &id));
    assert(!Order_Checkout(&db, 1001, &cart, "2026-02-30 12:00:00", &id));
    assert(!Order_Checkout(&db, 9999, &cart, timestamp, &id));
    assert(!Order_Checkout(&db, 1001, &cart, timestamp, NULL));
    assert(memcmp(&db, &before, sizeof db) == 0 && id == 99);
    cart.items[0].unit_price = 1;
    cart.items[0].total = 2;
    cart.total = 2;
    assert(!Order_Checkout(&db, 1001, &cart, timestamp, &id));
    assert(memcmp(&db, &before, sizeof db) == 0);
    cart = make_cart();
    assert(Order_Checkout(&db, 1001, &cart, timestamp, &id));
    assert(id == 1 && db.order_count == 1 && db.customers[0].balance == 5200);
    assert(db.orders[0].total == 4800 && db.orders[0].status == 0);
    assert(!strcmp(db.orders[0].created, timestamp));
    /* Historical snapshots do not change when menu metadata changes. */
    strcpy(db.options[8].name, "New name");
    db.options[8].price = 999;
    assert(!strcmp(db.orders[0].items[0].choices[2], "Margherita"));
    assert(db.orders[0].items[0].unit_price == 2400);
}

static void test_capacity_queries_and_status(void) {
    Order cart;
    int id = -1, cursor = 0;
    const Order *record;
    reset();
    cart = make_cart();
    db.order_count = MAX_ORDERS;
    before = db;
    assert(!Order_Checkout(&db, 1001, &cart, timestamp, &id));
    assert(memcmp(&db, &before, sizeof db) == 0 && id == -1);
    db.order_count = 0;
    assert(Order_Checkout(&db, 1001, &cart, timestamp, &id));
    record = Order_FindNextForCustomer(&db, 1001, &cursor);
    assert(record == &db.orders[0] && cursor == 1);
    assert(Order_FindNextForCustomer(&db, 1001, &cursor) == NULL);
    assert(Order_Find(&db, 0) == NULL && Order_Find(&db, 2) == NULL);
    assert(Order_AdvanceStatus(&db, 1)->status == 1);
    assert(Order_AdvanceStatus(&db, 1)->status == 2);
    before = db;
    assert(Order_AdvanceStatus(&db, 1) == NULL);
    assert(Order_AdvanceStatus(&db, 2) == NULL);
    assert(memcmp(&db, &before, sizeof db) == 0);
    assert(!strcmp(Order_GetStatusName(2), "Completed"));
    assert(!strcmp(Order_GetStatusName(-1), "Unknown"));
}

int main(void) {
    test_item_validation();
    test_cart_limits_and_removal();
    test_checkout_is_atomic();
    test_capacity_queries_and_status();
    puts("Order business tests passed: validation, carts, atomic checkout, queries and status.");
    return 0;
}
