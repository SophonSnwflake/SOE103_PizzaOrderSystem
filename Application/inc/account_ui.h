#ifndef SOE103_ACCOUNT_UI_H
#define SOE103_ACCOUNT_UI_H
#include "model.h"
void register_customer(Database *db);
Customer *login_customer(Database *db);
const char *edit_profile(Customer *customer);
void change_password(Customer *customer);
const char *manage_customers(Database *db);
void deposit(Customer *customer);
#endif
