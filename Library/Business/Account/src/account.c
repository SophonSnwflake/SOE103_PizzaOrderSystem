/**
 * @file account.c
 * @brief Account rules that change memory without terminal or file access.
 */
#include "account.h"
#include "validation.h"
#include <string.h>

Customer *Account_Find(Database *db, int id)
{
    int i;

    if (db == NULL) {
        return NULL;
    }
    if (db->customer_count < 0 || db->customer_count > MAX_CUSTOMERS) {
        return NULL;
    }

    for (i = 0; i < db->customer_count; i++) {
        Customer *customer = &db->customers[i];
        if (customer->id == id && customer->active) {
            return customer;
        }
    }
    return NULL;
}

int Account_Create(Database *db, const char *name, const char *phone, const char *password)
{
    Customer customer = {0};

    if (db == NULL) {
        return 0;
    }
    if (db->customer_count < 0 || db->customer_count >= MAX_CUSTOMERS) {
        return 0;
    }
    if (!Validation_IsNameValid(name)) {
        return 0;
    }
    if (!Validation_IsPhoneValid(phone)) {
        return 0;
    }
    if (!Validation_IsPasswordValid(password)) {
        return 0;
    }

    /* Prepare a complete record before adding it to the database. */
    customer.id = db->customer_count + 1001;
    customer.active = 1;
    strcpy(customer.name, name);
    strcpy(customer.phone, phone);
    strcpy(customer.password, password);

    db->customers[db->customer_count] = customer;
    db->customer_count += 1;
    return customer.id;
}

int Account_CheckPassword(const Customer *customer, const char *password)
{
    if (customer == NULL) {
        return 0;
    }
    if (!customer->active) {
        return 0;
    }
    if (!Validation_IsPasswordValid(password)) {
        return 0;
    }
    if (!Validation_IsPasswordValid(customer->password)) {
        return 0;
    }
    if (strcmp(customer->password, password) != 0) {
        return 0;
    }
    return 1;
}

Customer *Account_Authenticate(Database *db, int id, const char *password)
{
    Customer *customer;

    customer = Account_Find(db, id);
    if (!Account_CheckPassword(customer, password)) {
        return NULL;
    }
    return customer;
}

int Account_UpdateProfile(Customer *customer, const char *name, const char *phone)
{
    if (customer == NULL) {
        return 0;
    }
    if (!customer->active) {
        return 0;
    }
    if (!Validation_IsNameValid(name)) {
        return 0;
    }
    if (!Validation_IsPhoneValid(phone)) {
        return 0;
    }
    if (strcmp(customer->name, name) == 0 && strcmp(customer->phone, phone) == 0) {
        return 0;
    }

    strcpy(customer->name, name);
    strcpy(customer->phone, phone);
    return 1;
}

int Account_ChangePassword(Customer *customer, const char *current, const char *next)
{
    if (!Account_CheckPassword(customer, current)) {
        return 0;
    }
    if (!Validation_IsPasswordValid(next)) {
        return 0;
    }
    if (strcmp(current, next) == 0) {
        return 0;
    }

    strcpy(customer->password, next);
    return 1;
}

int Account_Deposit(Customer *customer, int amount)
{
    if (customer == NULL) {
        return 0;
    }
    if (!customer->active) {
        return 0;
    }
    if (amount <= 0) {
        return 0;
    }
    if (customer->balance < 0 || customer->balance > MONEY_LIMIT) {
        return 0;
    }
    /* Check the remaining room before adding, so the sum cannot overflow. */
    if (amount > MONEY_LIMIT - customer->balance) {
        return 0;
    }

    customer->balance += amount;
    return 1;
}

int Account_CanRemove(const Customer *customer)
{
    if (customer == NULL) {
        return 0;
    }
    if (!customer->active) {
        return 0;
    }
    if (customer->balance != 0) {
        return 0;
    }
    return 1;
}

int Account_Remove(Customer *customer)
{
    if (!Account_CanRemove(customer)) {
        return 0;
    }
    /* Keep the record and ID because old orders still refer to this customer. */
    customer->active = 0;
    return 1;
}
