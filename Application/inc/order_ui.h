#ifndef SOE_ORDER_UI_H
#define SOE_ORDER_UI_H
#include "model.h"
int place_order(Database *db, Customer *customer);
void order_history(const Database *db, int customer_id);
const Order *manage_order_status(Database *db);
#endif
