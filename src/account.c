#include "pizza.h"
#include <stdio.h>
#include <string.h>

Customer *find_customer(Database *db, int id) {
    int i;
    for (i = 0; i < db->customer_count; ++i)
        if (db->customers[i].id == id && db->customers[i].active)
            return &db->customers[i];
    return NULL;
}
void register_customer(Database *db) {
    Customer c = {0};
    if (db->customer_count == MAX_CUSTOMERS) { puts("Customer capacity reached."); return; }
    if (!read_text("Name: ", c.name, TEXT_LEN) ||
        !read_phone("Telephone: ", c.phone) ||
        !read_text("Password (demo only): ", c.password, TEXT_LEN)) return;
    c.id = db->customer_count + 1001;
    c.active = 1;
    db->customers[db->customer_count++] = c;
    printf("Created account %d.\n", c.id);
}
Customer *login_customer(Database *db) {
    char password[TEXT_LEN];
    int id = read_int("Account number: ", 1001, 1000 + MAX_CUSTOMERS);
    Customer *c;
    if (id < 0 || !read_text("Password: ", password, TEXT_LEN)) return NULL;
    c = find_customer(db, id);
    if (!c || strcmp(password, c->password)) { puts("Invalid credentials."); return NULL; }
    return c;
}
void edit_profile(Customer *c) {
    char name[TEXT_LEN], phone[TEXT_LEN];
    if (!read_text("New name: ", name, TEXT_LEN) ||
        !read_phone("New telephone: ", phone)) return;
    strcpy(c->name, name);
    strcpy(c->phone, phone);
    puts("Profile updated.");
}
void change_password(Customer *c) {
    char current[TEXT_LEN], next[TEXT_LEN], confirm[TEXT_LEN];
    if (!read_text("Current password: ", current, TEXT_LEN)) return;
    if (strcmp(current, c->password)) { puts("Incorrect current password."); return; }
    if (!read_text("New password: ", next, TEXT_LEN) ||
        !read_text("Repeat new password: ", confirm, TEXT_LEN)) return;
    if (strcmp(next, confirm)) { puts("Passwords do not match; no change made."); return; }
    if (!strcmp(current, next)) { puts("New password must differ from the old password."); return; }
    strcpy(c->password, next);
    puts("Password changed.");
}
void manage_customers(Database *db) {
    int i, action, id;
    Customer *c;
    puts("\nCustomers:");
    for (i = 0; i < db->customer_count; ++i) {
        c = &db->customers[i];
        if (!c->active) continue;
        printf("%d | %s | %s | balance ", c->id, c->name, c->phone);
        print_money(c->balance); puts("");
    }
    puts("1 Add  2 Edit  3 Remove  0 Back");
    action = read_int("> ", 0, 3);
    if (action <= 0) return;
    if (action == 1) { register_customer(db); return; }
    id = read_int("Account number: ", 1001, 1000 + MAX_CUSTOMERS);
    if (id < 0) return;
    c = find_customer(db, id);
    if (!c) { puts("Account not found."); return; }
    if (action == 2) edit_profile(c);
    else {
        /* Keep the record and its ID for historical orders. */
        if (c->balance) { puts("Cannot remove an account with a nonzero balance."); return; }
        if (read_int("Confirm removal? 1 Yes, 0 No: ", 0, 1) != 1) return;
        c->active = 0;
        puts("Account removed; order history retained.");
    }
}
