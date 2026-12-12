/**
 * @file account.h
 * @brief Account operations and their return-value contracts.
 */
#ifndef SOE103_ACCOUNT_H
#define SOE103_ACCOUNT_H

#include "model.h"

/* These functions only read or change memory; they do not print or save files. */
/* Lookup and login return a customer pointer, or NULL if no account matches. */
Customer *Account_Find(Database *db, int id);
Customer *Account_Authenticate(Database *db, int id, const char *password);

/* Creation returns the new account ID, or 0 if the input cannot be accepted. */
int Account_Create(Database *db, const char *name, const char *phone, const char *password);

/* Checks return 1 for yes and 0 for no. */
int Account_CheckPassword(const Customer *customer, const char *password);
int Account_CanRemove(const Customer *customer);

/* Changes return 1 when a record changes, or 0 for rejection/no change. */
int Account_UpdateProfile(Customer *customer, const char *name, const char *phone);
int Account_ChangePassword(Customer *customer, const char *current, const char *next);
int Account_Deposit(Customer *customer, int amount);
int Account_Remove(Customer *customer);

#endif
