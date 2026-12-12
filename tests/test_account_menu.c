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
    Defaults_Init(&db);
    before = db;
    CHECK(!Account_Create(&db, "   ", "13800138000", "secret"));
    CHECK(!Account_Create(&db, too_long, "13800138000", "secret"));
    CHECK(!Account_Create(&db, "Alice", "bad", "secret"));
    CHECK(!Account_Create(&db, "Alice", "13800138000", ""));
    CHECK(!Account_Create(NULL, "Alice", "13800138000", "secret"));
    CHECK(memcmp(&before, &db, sizeof db) == 0);
    id = Account_Create(&db, "Alice", "13800138000", "secret");
    CHECK(id == 1001 && db.customer_count == 1);
    customer = Account_Authenticate(&db, id, "secret");
    CHECK(customer == &db.customers[0]);
    CHECK(!Account_Authenticate(&db, id, "wrong"));
    CHECK(!Account_Authenticate(&db, 9999, "secret"));
    CHECK(!Account_ChangePassword(customer, "wrong", "next"));
    CHECK(!Account_ChangePassword(customer, "secret", "secret"));
    CHECK(Account_ChangePassword(customer, "secret", "next"));
    CHECK(!Account_Authenticate(&db, id, "secret"));
    CHECK(Account_Authenticate(&db, id, "next") == customer);
    before = db;
    CHECK(!Account_UpdateProfile(customer, "   ", "13800138000"));
    CHECK(!Account_UpdateProfile(customer, "Alice", "123"));
    CHECK(!Account_Deposit(customer, 0));
    CHECK(!Account_Deposit(customer, -1));
    CHECK(!Account_Deposit(customer, INT_MAX));
    CHECK(memcmp(&before, &db, sizeof db) == 0);
    CHECK(Account_Deposit(customer, MONEY_LIMIT));
    CHECK(!Account_Deposit(customer, 1));
    CHECK(!Account_Remove(customer));
    CHECK(customer->active && customer->balance == MONEY_LIMIT);
    /* Existing balances may reach zero through a completed order. */
    customer->balance = 0;
    CHECK(Account_Remove(customer));
    CHECK(!Account_Find(&db, id));
    CHECK(!Account_Authenticate(&db, id, "next"));
    CHECK(db.customer_count == 1 && db.customers[0].id == id);
    CHECK(!Account_Deposit(customer, 1));

    Defaults_Init(&db);
    before = db;
    CHECK(!Menu_AddOption(&db, 0, "New", 100));
    CHECK(!Menu_AddOption(&db, 4, "New", 100));
    CHECK(!Menu_AddOption(&db, 1, "   ", 100));
    CHECK(!Menu_AddOption(&db, 1, too_long, 100));
    CHECK(!Menu_AddOption(&db, 1, "New", -1));
    CHECK(!Menu_AddOption(&db, 1, "New", INT_MAX));
    CHECK(memcmp(&before, &db, sizeof db) == 0);
    id = Menu_AddOption(&db, 1, "New", 100);
    CHECK(id == 11 && db.option_count == 11);
    CHECK(Menu_FindOption(&db, id) == &db.options[10]);
    option_before = db.options[10];
    CHECK(!Menu_UpdateOption(&db.options[10], too_long, 100));
    CHECK(!Menu_UpdateOption(&db.options[10], "New", -1));
    CHECK(memcmp(&option_before, &db.options[10], sizeof option_before) == 0);
    CHECK(Menu_UpdateOption(&db.options[10], "Renamed", 200));
    CHECK(db.options[10].id == id && db.options[10].kind == 1);
    CHECK(Menu_SetAvailability(&db, 1, 0));
    CHECK(Menu_SetAvailability(&db, 2, 0));
    CHECK(!Menu_SetAvailability(&db, 11, 0));
    CHECK(db.options[10].active);
    CHECK(Menu_SetAvailability(&db, 1, 1));
    CHECK(Menu_SetAvailability(&db, 11, 0));
    CHECK(!Menu_SetAvailability(&db, 11, 0));
    CHECK(!Menu_SetAvailability(&db, 11, 2));
    CHECK(!Menu_FindOption(&db, -1));
    CHECK(!Menu_FindOption(NULL, 1));
    CHECK(strcmp(Menu_GetCategoryName(1), "Crust") == 0);
    CHECK(strcmp(Menu_GetCategoryName(99), "") == 0);
    puts("Account and menu API boundary tests passed.");
    return 0;
}
