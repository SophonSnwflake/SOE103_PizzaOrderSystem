#ifndef SOE_ORDER_H
#define SOE_ORDER_H

#include "model.h"

/* All business functions are independent of terminal input and file storage. */
typedef enum {
    ORDER_INVALID = 0,
    ORDER_OK = 1,
    ORDER_LIMIT_EXCEEDED = -1,
    ORDER_CAPACITY_REACHED = -2
} OrderResult;

const char *order_status_name(int status);
/* Write item only on success; option IDs must identify active crust/size/topping. */
OrderResult order_build_item(const Database *db, const int option_ids[3],
                             int quantity, OrderItem *item);
/* These operations modify only an unpaid, caller-owned cart. */
OrderResult order_cart_add(Order *cart, const OrderItem *item);
int order_cart_remove(Order *cart, int index);
/* Commit debit and order append together in memory. The application saves once.
   On failure db and order_id are unchanged. created is YYYY-MM-DD HH:MM:SS. */
int order_checkout(Database *db, int customer_id, const Order *cart,
                   const char *created, int *order_id);
const Order *order_find(const Database *db, int order_id);
/* Start cursor at zero; successive calls return this customer's orders. */
const Order *order_next_for_customer(const Database *db, int customer_id, int *cursor);
/* Completed orders cannot advance; failure changes nothing. */
const Order *order_advance_status(Database *db, int order_id);

#endif
