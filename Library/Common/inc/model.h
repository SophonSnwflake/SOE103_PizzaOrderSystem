#ifndef SOE_MODEL_H
#define SOE_MODEL_H
#include "pizza_config.h"

/* Persisted v2 layout: do not reorder fields or change capacities. */
/* Money is stored as integer cents, never floating-point values. */
typedef struct {
    int id, active, balance;
    char name[TEXT_LEN], phone[TEXT_LEN], password[TEXT_LEN];
} Customer;

typedef struct {
    int id, active, kind, price; /* 1 = crust, 2 = size, 3 = topping */
    char name[TEXT_LEN];
} MenuOption;

typedef struct {
    int quantity, unit_price, total;
    int option_ids[3];
    char choices[3][TEXT_LEN]; /* Snapshot: menu edits must not rewrite history. */
} OrderItem;

typedef struct {
    int id, customer_id, item_count, total;
    int status; /* 0 = pending, 1 = preparing, 2 = completed */
    char created[TEXT_LEN];
    OrderItem items[MAX_ITEMS];
} Order;

typedef struct {
    unsigned int version;
    int customer_count, option_count, order_count;
    Customer customers[MAX_CUSTOMERS];
    MenuOption options[MAX_OPTIONS];
    Order orders[MAX_ORDERS];
} Database;

#endif
