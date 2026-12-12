/** @file order_ui.h
 * @brief Customer and manager order screens.
 */
#ifndef SOE_ORDER_UI_H
#define SOE_ORDER_UI_H

#include "model.h"

/* Read choices and confirm payment. Return the new order ID, or zero on cancel or failure. */
int OrderUi_PlaceOrder(Database *db, Customer *customer);

void OrderUi_ShowHistory(const Database *db, int customerId);

/* Ask the manager to confirm the next preparation status. */
const Order *OrderUi_ManageStatus(Database *db);

#endif
