/* Direct API checks: invalid inputs must not partially mutate business records. */
#include "account.h"
#include "menu.h"
#include "defaults.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "Check failed at line %d: %s\n", __LINE__, #condition); return 1; \
} } while (0)

static Database db, before;

int main(void) {
    Customer *customer;
    MenuOption option_before;
    char too_long[TEXT_LEN + 1];
    int id;
    memset(too_long, 'x', sizeof too_long - 1);
    too_long[sizeof too_long - 1] = '\0';
    defaults(&db);
    before = db;
    CHECK(!account_create(&db, "   ", "13800138000", "secret"));
    CHECK(!account_create(&db, too_long, "13800138000", "secret"));
    CHECK(!account_create(&db, "Alice", "bad", "secret"));
    CHECK(!account_create(&db, "Alice", "13800138000", ""));
    CHECK(!account_create(NULL, "Alice", "13800138000", "secret"));
    CHECK(memcmp(&before, &db, sizeof db) == 0);
    id = account_create(&db, "Alice", "13800138000", "secret");
    CHECK(id == 1001 && db.customer_count == 1);
    customer = account_authenticate(&db, id, "secret");
    CHECK(customer == &db.customers[0]);
    CHECK(!account_authenticate(&db, id, "wrong"));
    CHECK(!account_authenticate(&db, 9999, "secret"));
    CHECK(!account_change_password(customer, "wrong", "next"));
    CHECK(!account_change_password(customer, "secret", "secret"));
    CHECK(account_change_password(customer, "secret", "next"));
    CHECK(!account_authenticate(&db, id, "secret"));
    CHECK(account_authenticate(&db, id, "next") == customer);
    before = db;
    CHECK(!update_customer_profile(customer, "   ", "13800138000"));
    CHECK(!update_customer_profile(customer, "Alice", "123"));
    CHECK(!account_deposit(customer, 0));
    CHECK(!account_deposit(customer, -1));
    CHECK(!account_deposit(customer, INT_MAX));
    CHECK(memcmp(&before, &db, sizeof db) == 0);
    CHECK(account_deposit(customer, MONEY_LIMIT));
    CHECK(!account_deposit(customer, 1));
    CHECK(!account_remove(customer));
    CHECK(customer->active && customer->balance == MONEY_LIMIT);
    /* Existing balances may reach zero through a completed order. */
    customer->balance = 0;
    CHECK(account_remove(customer));
    CHECK(!find_customer(&db, id));
    CHECK(!account_authenticate(&db, id, "next"));
    CHECK(db.customer_count == 1 && db.customers[0].id == id);
    CHECK(!account_deposit(customer, 1));

    defaults(&db);
    before = db;
    CHECK(!menu_add_option(&db, 0, "New", 100));
    CHECK(!menu_add_option(&db, 4, "New", 100));
    CHECK(!menu_add_option(&db, 1, "   ", 100));
    CHECK(!menu_add_option(&db, 1, too_long, 100));
    CHECK(!menu_add_option(&db, 1, "New", -1));
    CHECK(!menu_add_option(&db, 1, "New", INT_MAX));
    CHECK(memcmp(&before, &db, sizeof db) == 0);
    id = menu_add_option(&db, 1, "New", 100);
    CHECK(id == 11 && db.option_count == 11);
    CHECK(menu_find_option(&db, id) == &db.options[10]);
    option_before = db.options[10];
    CHECK(!update_menu_option(&db.options[10], too_long, 100));
    CHECK(!update_menu_option(&db.options[10], "New", -1));
    CHECK(memcmp(&option_before, &db.options[10], sizeof option_before) == 0);
    CHECK(update_menu_option(&db.options[10], "Renamed", 200));
    CHECK(db.options[10].id == id && db.options[10].kind == 1);
    CHECK(menu_set_availability(&db, 1, 0));
    CHECK(menu_set_availability(&db, 2, 0));
    CHECK(!menu_set_availability(&db, 11, 0));
    CHECK(db.options[10].active);
    CHECK(menu_set_availability(&db, 1, 1));
    CHECK(menu_set_availability(&db, 11, 0));
    CHECK(!menu_set_availability(&db, 11, 0));
    CHECK(!menu_set_availability(&db, 11, 2));
    CHECK(!menu_find_option(&db, -1));
    CHECK(!menu_find_option(NULL, 1));
    CHECK(strcmp(menu_category_name(1), "Crust") == 0);
    CHECK(strcmp(menu_category_name(99), "") == 0);
    puts("Account and menu API boundary tests passed.");
    return 0;
}
