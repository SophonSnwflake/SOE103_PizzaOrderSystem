/**
 * @file account_ui.c
 * @brief Terminal input and display for account operations.
 */
#include "account_ui.h"
#include "account.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>

/* Check capacity, read the fields, then append the new customer record. */
void AccountUi_Register(Database *db)
{
    Customer customer = {0};
    if (db->customer_count == MAX_CUSTOMERS) {
        puts("Customer capacity reached.");
        return;
    }
    if (!Input_ReadName("Name: ", customer.name)) {
        return;
    }
    if (!Input_ReadPhone("Telephone: ", customer.phone)) {
        return;
    }
    if (!Input_ReadText("Password (demo only): ", customer.password, TEXT_LEN)) {
        return;
    }
    Account_Create(db, customer.name, customer.phone, customer.password);
}

/* Read the account number and password, then return the matching active customer. */
Customer *AccountUi_Login(Database *db)
{
    char password[TEXT_LEN];
    int id = Input_ReadInt("Account number: ", 1001, 1000 + MAX_CUSTOMERS);
    Customer *customer;
    if (id < 0) {
        return NULL;
    }
    if (!Input_ReadText("Password: ", password, TEXT_LEN)) {
        return NULL;
    }
    customer = Account_Authenticate(db, id, password);
    if (!customer) {
        puts("Invalid credentials.");
        return NULL;
    }
    return customer;
}

/* Read a new name and phone and update the record if either value changes. */
const char *AccountUi_EditProfile(Customer *customer)
{
    char name[TEXT_LEN], phone[TEXT_LEN];
    if (!Input_ReadName("New name: ", name)) {
        return NULL;
    }
    if (!Input_ReadPhone("New telephone: ", phone)) {
        return NULL;
    }
    if (Account_UpdateProfile(customer, name, phone)) {
        return "Profile updated.";
    }
    puts("Profile unchanged.");
    return NULL;
}

/* Verify the current password, then require two matching new entries. */
void AccountUi_ChangePassword(Customer *customer)
{
    char current[TEXT_LEN], next[TEXT_LEN], confirm[TEXT_LEN];
    if (!Input_ReadText("Current password: ", current, TEXT_LEN)) {
        return;
    }
    if (!Account_CheckPassword(customer, current)) {
        puts("Incorrect current password.");
        return;
    }
    if (!Input_ReadText("New password: ", next, TEXT_LEN)) {
        return;
    }
    if (!Input_ReadText("Repeat new password: ", confirm, TEXT_LEN)) {
        return;
    }
    if (strcmp(next, confirm) != 0) {
        puts("Passwords do not match; no change made.");
        return;
    }
    if (strcmp(current, next) == 0) {
        puts("New password must differ from the old password.");
        return;
    }
    /* Store the new password only after every check passes. */
    Account_ChangePassword(customer, current, next);
}

/* Print every active customer and the current balance. */
static void listCustomers(const Database *db)
{
    int i;
    puts("\nCustomers:");
    for (i = 0; i < db->customer_count; i++) {
        const Customer *customer = &db->customers[i];
        if (!customer->active) {
            continue;
        }
        printf("%d | %s | %s | balance ", customer->id, customer->name, customer->phone);
        Output_PrintMoney(customer->balance);
        puts("");
    }
}

/* Show the customer menu and stage one add, edit, or remove operation. */
const char *AccountUi_ManageCustomers(Database *db)
{
    int action, id;
    Customer *customer;
    listCustomers(db);
    puts("1 Add  2 Edit  3 Remove  0 Back");
    action = Input_ReadInt("> ", 0, 3);
    if (action <= 0) {
        return NULL;
    }
    if (action == 1) {
        /* The save handler reports the account number for both registration menus. */
        AccountUi_Register(db);
        return NULL;
    }
    id = Input_ReadInt("Account number: ", 1001, 1000 + MAX_CUSTOMERS);
    if (id < 0) {
        return NULL;
    }
    customer = Account_Find(db, id);
    if (!customer) {
        puts("Account not found.");
        return NULL;
    }
    if (action == 2) {
        return AccountUi_EditProfile(customer);
    }
    if (!Account_CanRemove(customer)) {
        puts("Cannot remove an account with a nonzero balance.");
        return NULL;
    }
    if (Input_ReadInt("Confirm removal? 1 Yes, 0 No: ", 0, 1) != 1) {
        return NULL;
    }
    /* Keep the inactive record and its ID for historical orders. */
    Account_Remove(customer);
    return "Account removed; order history retained.";
}


/* Balance input belongs to the CLI; validation and mutation belong to Account. */
void AccountUi_Deposit(Customer *customer)
{
    int amount = Input_ReadMoney("Deposit amount: ", 1);
    if (amount < 0) {
        return;
    }
    if (!Account_Deposit(customer, amount)) {
        puts("Balance limit exceeded.");
    }
}
