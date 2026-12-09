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

/* [4] Apply validated profile fields independently of the CLI and storage. */
int update_customer_profile(Customer *c, const char *name, const char *phone) {
    if (!strcmp(c->name, name) && !strcmp(c->phone, phone)) return 0;
    strcpy(c->name, name);
    strcpy(c->phone, phone);
    return 1;
}

/* [4] A balance must reach zero before an active account can be removed. */
int customer_can_be_removed(const Customer *c) {
    return c->active && c->balance == 0;
}

void register_customer(Database *db) {
    Customer c = {0};
    if (db->customer_count == MAX_CUSTOMERS) { puts("Customer capacity reached."); return; }
    if (!read_name("Name: ", c.name) ||
        !read_phone("Telephone: ", c.phone) ||
        !read_text("Password (demo only): ", c.password, TEXT_LEN)) return;
    c.id = db->customer_count + 1001;
    c.active = 1;
    db->customers[db->customer_count++] = c;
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
const char *edit_profile(Customer *c) {
    char name[TEXT_LEN], phone[TEXT_LEN];
    if (!read_name("New name: ", name) || !read_phone("New telephone: ", phone)) return NULL;
    if (update_customer_profile(c, name, phone)) return "Profile updated.";
    puts("Profile unchanged.");
    return NULL;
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
}
static void list_customers(const Database *db) {
    int i;
    puts("\nCustomers:");
    for (i = 0; i < db->customer_count; ++i) {
        const Customer *c = &db->customers[i];
        if (!c->active) continue;
        printf("%d | %s | %s | balance ", c->id, c->name, c->phone);
        print_money(c->balance); puts("");
    }
}

const char *manage_customers(Database *db) {
    int action, id;
    Customer *c;
    list_customers(db);
    puts("1 Add  2 Edit  3 Remove  0 Back");
    action = read_int("> ", 0, 3);
    if (action <= 0) return NULL;
    if (action == 1) {
        /* The save handler reports the account number for both registration menus. */
        register_customer(db);
        return NULL;
    }
    id = read_int("Account number: ", 1001, 1000 + MAX_CUSTOMERS);
    if (id < 0) return NULL;
    c = find_customer(db, id);
    if (!c) { puts("Account not found."); return NULL; }
    if (action == 2) return edit_profile(c);
    if (!customer_can_be_removed(c)) {
        puts("Cannot remove an account with a nonzero balance.");
        return NULL;
    }
    if (read_int("Confirm removal? 1 Yes, 0 No: ", 0, 1) != 1) return NULL;
    /* Keep the inactive record and its ID for historical orders. */
    c->active = 0;
    return "Account removed; order history retained.";
}
