/* Terminal interaction for accounts; business rules live in Library/Business/Account. */
#include "account_ui.h"
#include "account.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>

/* Check capacity, read the fields, then append the new customer record. */
void register_customer(Database *db) {
    Customer customer = {0};
    if (db->customer_count == MAX_CUSTOMERS) {
        puts("Customer capacity reached.");
        return;
    }
    if (!read_name("Name: ", customer.name) ||
        !read_phone("Telephone: ", customer.phone) ||
        !read_text("Password (demo only): ", customer.password, TEXT_LEN)) {
        return;
    }
    (void)account_create(db, customer.name, customer.phone, customer.password);
}

/* Read the account number and password, then return the matching active customer. */
Customer *login_customer(Database *db) {
    char password[TEXT_LEN];
    int id = read_int("Account number: ", 1001, 1000 + MAX_CUSTOMERS);
    Customer *customer;
    if (id < 0 || !read_text("Password: ", password, TEXT_LEN)) {
        return NULL;
    }
    customer = account_authenticate(db, id, password);
    if (!customer) {
        puts("Invalid credentials.");
        return NULL;
    }
    return customer;
}

/* Read a new name and phone and update the record if either value changes. */
const char *edit_profile(Customer *customer) {
    char name[TEXT_LEN], phone[TEXT_LEN];
    if (!read_name("New name: ", name) || !read_phone("New telephone: ", phone)) {
        return NULL;
    }
    if (update_customer_profile(customer, name, phone)) {
        return "Profile updated.";
    }
    puts("Profile unchanged.");
    return NULL;
}

/* Verify the current password, then require two matching new entries. */
void change_password(Customer *customer) {
    char current[TEXT_LEN], next[TEXT_LEN], confirm[TEXT_LEN];
    if (!read_text("Current password: ", current, TEXT_LEN)) {
        return;
    }
    if (!account_password_matches(customer, current)) {
        puts("Incorrect current password.");
        return;
    }
    if (!read_text("New password: ", next, TEXT_LEN) ||
        !read_text("Repeat new password: ", confirm, TEXT_LEN)) {
        return;
    }
    if (strcmp(next, confirm)) {
        puts("Passwords do not match; no change made.");
        return;
    }
    if (strcmp(current, next) == 0) {
        puts("New password must differ from the old password.");
        return;
    }
    /* Store the new password only after every check passes. */
    (void)account_change_password(customer, current, next);
}

/* Print every active customer and the current balance. */
static void list_customers(const Database *db) {
    int i;
    puts("\nCustomers:");
    for (i = 0; i < db->customer_count; ++i) {
        const Customer *customer = &db->customers[i];
        if (!customer->active) {
            continue;
        }
        printf("%d | %s | %s | balance ", customer->id, customer->name, customer->phone);
        print_money(customer->balance);
        puts("");
    }
}

/* Show the customer menu and stage one add, edit, or remove operation. */
const char *manage_customers(Database *db) {
    int action, id;
    Customer *customer;
    list_customers(db);
    puts("1 Add  2 Edit  3 Remove  0 Back");
    action = read_int("> ", 0, 3);
    if (action <= 0) {
        return NULL;
    }
    if (action == 1) {
        /* The save handler reports the account number for both registration menus. */
        register_customer(db);
        return NULL;
    }
    id = read_int("Account number: ", 1001, 1000 + MAX_CUSTOMERS);
    if (id < 0) {
        return NULL;
    }
    customer = find_customer(db, id);
    if (!customer) {
        puts("Account not found.");
        return NULL;
    }
    if (action == 2) {
        return edit_profile(customer);
    }
    if (!customer_can_be_removed(customer)) {
        puts("Cannot remove an account with a nonzero balance.");
        return NULL;
    }
    if (read_int("Confirm removal? 1 Yes, 0 No: ", 0, 1) != 1) {
        return NULL;
    }
    /* Keep the inactive record and its ID for historical orders. */
    (void)account_remove(customer);
    return "Account removed; order history retained.";
}


/* Balance input belongs to the CLI; validation and mutation belong to Account. */
void deposit(Customer *customer) {
    int amount = read_money("Deposit amount: ", 1);
    if (amount < 0) {
        return;
    }
    if (!account_deposit(customer, amount)) {
        puts("Balance limit exceeded.");
    }
}
