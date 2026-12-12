/* Customer business rules. Mutations are staged in memory; the application saves. */
#include "account.h"
#include "validation.h"
#include <string.h>

Customer *find_customer(Database *db, int id) {
    int i;
    if (!db || db->customer_count < 0 || db->customer_count > MAX_CUSTOMERS) {
        return NULL;
    }
    for (i = 0; i < db->customer_count; ++i) {
        if (db->customers[i].id == id && db->customers[i].active) {
            return &db->customers[i];
        }
    }
    return NULL;
}

int account_create(Database *db, const char *name, const char *phone, const char *password) {
    Customer customer = {0};
    if (!db || db->customer_count < 0 || db->customer_count >= MAX_CUSTOMERS ||
        !name_valid(name) || !phone_valid(phone) || !password_valid(password)) {
        return 0;
    }
    customer.id = db->customer_count + 1001;
    customer.active = 1;
    strcpy(customer.name, name);
    strcpy(customer.phone, phone);
    strcpy(customer.password, password);
    db->customers[db->customer_count++] = customer;
    return customer.id;
}

int account_password_matches(const Customer *customer, const char *password) {
    return customer && customer->active && password_valid(password) &&
        password_valid(customer->password) && strcmp(customer->password, password) == 0;
}

Customer *account_authenticate(Database *db, int id, const char *password) {
    Customer *customer = find_customer(db, id);
    return account_password_matches(customer, password) ? customer : NULL;
}

int update_customer_profile(Customer *customer, const char *name, const char *phone) {
    if (!customer || !customer->active || !name_valid(name) || !phone_valid(phone)) {
        return 0;
    }
    if (strcmp(customer->name, name) == 0 && strcmp(customer->phone, phone) == 0) {
        return 0;
    }
    strcpy(customer->name, name);
    strcpy(customer->phone, phone);
    return 1;
}

int account_change_password(Customer *customer, const char *current, const char *next) {
    if (!account_password_matches(customer, current) || !password_valid(next) ||
        strcmp(current, next) == 0) {
        return 0;
    }
    strcpy(customer->password, next);
    return 1;
}

int account_deposit(Customer *customer, int amount) {
    if (!customer || !customer->active || amount <= 0 ||
        customer->balance < 0 || customer->balance > MONEY_LIMIT ||
        amount > MONEY_LIMIT - customer->balance) {
        return 0;
    }
    customer->balance += amount;
    return 1;
}

int customer_can_be_removed(const Customer *customer) {
    return customer && customer->active && customer->balance == 0;
}

int account_remove(Customer *customer) {
    if (!customer_can_be_removed(customer)) {
        return 0;
    }
    /* Keep the record and ID: historical orders still refer to this customer. */
    customer->active = 0;
    return 1;
}
