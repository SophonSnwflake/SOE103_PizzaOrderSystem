/* Program entry point, role menus, and save/rollback coordination. */
#include "account_ui.h"
#include "menu_ui.h"
#include "order_ui.h"
#include "statistics_ui.h"
#include "order.h"
#include "storage.h"
#include "utils.h"
#include <errno.h>
#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* These two large copies are shared by the menus, rather than put on the stack. */
static Database s_database;
static Database s_databaseBeforeChange;
static const char *s_databasePath;

/* Copy the current database so a failed operation can be undone. */
static void beginChange(void)
{
    s_databaseBeforeChange = s_database;
}

/* Save the staged change, or restore the previous copy on cancel or failure. */
static int finishChange(void)
{
    if (Input_GetCommand() != INPUT_NORMAL) {
        s_database = s_databaseBeforeChange;
        Input_ClearBack();
        return 0;
    }
    if (memcmp(&s_databaseBeforeChange, &s_database, sizeof s_database) == 0) {
        return 0;
    }
    if (!Storage_Save(&s_database, s_databasePath)) {
        s_database = s_databaseBeforeChange;
        puts("Change rolled back. Nothing from this operation was saved.");
        return 0;
    }
    puts("Changes saved.");
    /* Both registration menus append one customer to the database. */
    if (s_database.customer_count > s_databaseBeforeChange.customer_count) {
        const Customer *created = &s_database.customers[s_database.customer_count - 1];
        printf("Created account %d.\n", created->id);
    }
    return 1;
}

/* Run the customer menu until logout, /exit, or end of input. */
static void customerSession(Customer *customer)
{
    int action;
    while (Input_GetCommand() != INPUT_EXIT) {
        int orderId = 0;
        const char *savedMessage = NULL;
        printf("\nAccount %d | %s | Balance: ", customer->id, customer->name);
        Output_PrintMoney(customer->balance);
        puts("\n1 Order  2 Order history  3 Deposit  4 Edit profile  5 Change password  0 Logout");
        action = Input_ReadInt("> ", 0, 5);
        if (action <= 0) {
            return;
        }
        if (action == 2) {
            OrderUi_ShowHistory(&s_database, customer->id);
            continue;
        }
        beginChange();
        switch (action) {
            case 1:
                orderId = OrderUi_PlaceOrder(&s_database, customer);
                break;
            case 3:
                AccountUi_Deposit(customer);
                break;
            case 4:
                savedMessage = AccountUi_EditProfile(customer);
                break;
            case 5:
                AccountUi_ChangePassword(customer);
                break;
        }
        /* Save first. Only then tell the customer that the operation succeeded. */
        if (!finishChange()) {
            continue;
        }
        if (savedMessage != NULL) {
            puts(savedMessage);
        }
        if (action == 5) {
            puts("Password changed.");
        }
        if (orderId != 0) {
            printf("Order #%d paid. Status: Pending.\n", orderId);
            printf("Balance after payment: ");
            Output_PrintMoney(customer->balance);
            puts("");
        }
    }
}

/* Check the manager password, then run the manager menu. */
static void managerSession(void)
{
    char password[TEXT_LEN];
    const char *expected = getenv("PIZZA_MANAGER_PASSWORD");
    int action;
    if (expected == NULL) {
        expected = "admin123";
    } else if (expected[0] == '\0') {
        expected = "admin123";
    }
    if (!Input_ReadText("Manager password: ", password, TEXT_LEN)) {
        return;
    }
    if (strcmp(password, expected) != 0) {
        puts("Invalid credentials.");
        return;
    }
    while (Input_GetCommand() != INPUT_EXIT) {
        const char *savedMessage = NULL;
        const Order *changedOrder = NULL;
        puts("\nManager: 1 Menu/prices  2 Customers  3 Sales statistics  4 Order status  0 Logout");
        action = Input_ReadInt("> ", 0, 4);
        if (action <= 0) {
            return;
        }
        if (action == 3) {
            StatisticsUi_ShowSales(&s_database);
            Input_ClearBack();
            continue;
        }
        beginChange();
        switch (action) {
            case 1:
                savedMessage = MenuUi_Manage(&s_database);
                break;
            case 2:
                savedMessage = AccountUi_ManageCustomers(&s_database);
                break;
            case 4:
                changedOrder = OrderUi_ManageStatus(&s_database);
                break;
        }
        /* A failed save must not display a success message. */
        if (!finishChange()) {
            continue;
        }
        if (savedMessage != NULL) {
            puts(savedMessage);
        }
        if (changedOrder != NULL) {
            printf("Order #%d status: %s.\n",
                   changedOrder->id, Order_GetStatusName(changedOrder->status));
        }
    }
}

/* Load the database and run the main menu until the user exits. */
int main(int argc, char **argv)
{
    int action;
    Customer *customer;
    if (argc > 2) {
        fprintf(stderr, "Usage: %s [database-file]\n", argv[0]);
        return 1;
    }
    /* Explicit paths are untouched; the default lives outside build artifacts. */
    if (argc == 2) {
        s_databasePath = argv[1];
    } else {
        int directoryResult;
        s_databasePath = "data/pizza.db";
#ifdef _WIN32
        directoryResult = _mkdir("data");
#else
        directoryResult = mkdir("data", 0777);
#endif
        if (directoryResult != 0) {
            if (errno != EEXIST) {
                perror("Cannot create data directory");
                return 1;
            }
        }
    }
    if (!Storage_Load(&s_database, s_databasePath)) {
        return 1;
    }
    puts("Pizza Ordering System - SOE103 v0.2");
    puts("At ANY input: /back cancels the current operation; /exit quits safely.");
    while (Input_GetCommand() != INPUT_EXIT) {
        puts("\n1 Register  2 Customer login  3 Manager login  4 View menu  0 Exit");
        action = Input_ReadInt("> ", 0, 4);
        if (action < 0) {
            Input_ClearBack();
            continue;
        }
        if (action == 0) {
            break;
        }
        switch (action) {
            case 1:
                beginChange();
                AccountUi_Register(&s_database);
                finishChange();
                break;
            case 2:
                customer = AccountUi_Login(&s_database);
                if (customer != NULL) {
                    customerSession(customer);
                }
                break;
            case 3:
                managerSession();
                break;
            case 4:
                MenuUi_Show(&s_database);
                break;
        }
        Input_ClearBack();
    }
    puts("Goodbye.");
    return 0;
}
