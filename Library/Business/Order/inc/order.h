/** @file order.h
 * @brief Order operations used by the application.
 */
#ifndef SOE_ORDER_H
#define SOE_ORDER_H

#include "model.h"

/* Return values for making an item or adding it to a cart. */
typedef enum {
    ORDER_INVALID = 0,
    ORDER_OK = 1,
    ORDER_LIMIT_EXCEEDED = -1,
    ORDER_CAPACITY_REACHED = -2
} OrderResult;

const char *Order_GetStatusName(int status);

/* IDs select one active crust, size and topping. Only success changes item. */
OrderResult Order_BuildItem(const Database *db, const int optionIds[3],
                             int quantity, OrderItem *item);

/* Cart operations do not edit an already paid order. */
OrderResult Order_AddCartItem(Order *cart, const OrderItem *item);
int Order_RemoveCartItem(Order *cart, int index);

/* Check the cart, then deduct the balance and add the order in memory.
   The application saves both changes together. Failure leaves db and orderId
   unchanged. The time string must use YYYY-MM-DD HH:MM:SS. */
int Order_Checkout(Database *db, int customerId, const Order *cart,
                   const char *created, int *orderId);

const Order *Order_Find(const Database *db, int orderId);

/* Set cursor to zero before the first call. Each call finds the next matching order. */
const Order *Order_FindNextForCustomer(const Database *db, int customerId, int *cursor);

/* Move forward one preparation step. A completed order stays unchanged. */
const Order *Order_AdvanceStatus(Database *db, int orderId);

#endif
