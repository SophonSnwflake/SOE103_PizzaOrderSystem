#ifndef SOE103_ACCOUNT_H
#define SOE103_ACCOUNT_H

#include "model.h"

/* Business operations never read the terminal, print, or save files.
   Integer mutation results are 1 for a change and 0 for rejection/no change,
   except account_create(), which returns the new account ID or 0. */
Customer *find_customer(Database *db, int id);
int account_create(Database *db, const char *name, const char *phone, const char *password);
Customer *account_authenticate(Database *db, int id, const char *password);
int account_password_matches(const Customer *customer, const char *password);
int update_customer_profile(Customer *customer, const char *name, const char *phone);
int account_change_password(Customer *customer, const char *current, const char *next);
int account_deposit(Customer *customer, int amount);
int customer_can_be_removed(const Customer *customer);
int account_remove(Customer *customer);

#endif
