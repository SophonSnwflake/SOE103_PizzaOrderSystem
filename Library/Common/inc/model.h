#ifndef SOE_MODEL_H
#define SOE_MODEL_H
#include "pizza_config.h"

/* Persisted v2 layout: do not reorder fields or change capacities. */
/* Money is stored as integer cents, never floating-point values. */
typedef struct {
    int id;
    int active;
    int balance;
    char name[TEXT_LEN];
    char phone[TEXT_LEN];
    char password[TEXT_LEN];
} Customer;

typedef struct {
    int id;
    int active;
    int kind; /* 1 = crust, 2 = size, 3 = topping */
    int price;
    char name[TEXT_LEN];
} MenuOption;

typedef struct {
    int quantity;
    int unit_price;
    int total;
    int option_ids[3];
    char choices[3][TEXT_LEN]; /* Snapshot: menu edits must not rewrite history. */
} OrderItem;

typedef struct {
    int id;
    int customer_id;
    int item_count;
    int total;
    int status; /* 0 = pending, 1 = preparing, 2 = completed */
    char created[TEXT_LEN];
    OrderItem items[MAX_ITEMS];
} Order;

typedef struct {
    unsigned int version;
    int customer_count;
    int option_count;
    int order_count;
    Customer customers[MAX_CUSTOMERS];
    MenuOption options[MAX_OPTIONS];
    Order orders[MAX_ORDERS];
} Database;

#endif
