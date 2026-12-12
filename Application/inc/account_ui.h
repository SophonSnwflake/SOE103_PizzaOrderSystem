/**
 * @file account_ui.h
 * @brief Account terminal entry points.
 */
#ifndef SOE103_ACCOUNT_UI_H
#define SOE103_ACCOUNT_UI_H

#include "model.h"

/* Read account input and call the account library. main.c saves any change. */
void AccountUi_Register(Database *db);
Customer *AccountUi_Login(Database *db);
void AccountUi_ChangePassword(Customer *customer);
void AccountUi_Deposit(Customer *customer);

/* Returned success messages are displayed only after main.c saves the change. */
const char *AccountUi_EditProfile(Customer *customer);
const char *AccountUi_ManageCustomers(Database *db);

#endif
