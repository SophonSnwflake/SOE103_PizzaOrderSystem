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
static Database database, database_before_change;
static const char *database_path;

/* Copy the current database so a failed operation can be undone. */
static void begin_change(void) {
    database_before_change = database;
}

/* Save the staged change, or restore the previous copy on cancel or failure. */
static int finish_change(void) {
    if (input_command() != INPUT_NORMAL) {
        database = database_before_change;
        input_clear_back();
        return 0;
    }
    if (memcmp(&database_before_change, &database, sizeof database) == 0) {
        return 0;
    }
    if (!storage_save(&database, database_path)) {
        database = database_before_change;
        puts("Change rolled back. Nothing from this operation was saved.");
        return 0;
    }
    puts("Changes saved.");
    /* Both registration menus append one customer to the database. */
    if (database.customer_count > database_before_change.customer_count) {
        const Customer *created = &database.customers[database.customer_count - 1];
        printf("Created account %d.\n", created->id);
    }
    return 1;
}

/* Run the customer menu until logout, /exit, or end of input. */
static void customer_session(Customer *customer) {
    int action;
    while (input_command() != INPUT_EXIT) {
        int order_id = 0;
        const char *saved_message = NULL;
        printf("\nAccount %d | %s | Balance: ", customer->id, customer->name);
        print_money(customer->balance);
        puts("\n1 Order  2 Order history  3 Deposit  4 Edit profile  5 Change password  0 Logout");
        action = read_int("> ", 0, 5);
        if (action <= 0) {
            return;
        }
        if (action == 2) {
            order_history(&database, customer->id);
            continue;
        }
        begin_change();
        switch (action) {
            case 1:
                order_id = place_order(&database, customer);
                break;
            case 3:
                deposit(customer);
                break;
            case 4:
                saved_message = edit_profile(customer);
                break;
            case 5:
                change_password(customer);
                break;
        }
        /* Save first. Only then tell the customer that the operation succeeded. */
        if (!finish_change()) {
            continue;
        }
        if (saved_message) {
            puts(saved_message);
        }
        if (action == 5) {
            puts("Password changed.");
        }
        if (order_id) {
            printf("Order #%d paid. Status: Pending.\n", order_id);
            printf("Balance after payment: ");
            print_money(customer->balance);
            puts("");
        }
    }
}

/* Check the manager password, then run the manager menu. */
static void manager_session(void) {
    char password[TEXT_LEN];
    const char *expected = getenv("PIZZA_MANAGER_PASSWORD");
    int action;
    if (!expected || !*expected) {
        expected = "admin123";
    }
    if (!read_text("Manager password: ", password, TEXT_LEN)) {
        return;
    }
    if (strcmp(password, expected)) {
        puts("Invalid credentials.");
        return;
    }
    while (input_command() != INPUT_EXIT) {
        const char *saved_message = NULL;
        const Order *changed_order = NULL;
        puts("\nManager: 1 Menu/prices  2 Customers  3 Sales statistics  4 Order status  0 Logout");
        action = read_int("> ", 0, 4);
        if (action <= 0) {
            return;
        }
        if (action == 3) {
            sales_statistics(&database);
            input_clear_back();
            continue;
        }
        begin_change();
        switch (action) {
            case 1:
                saved_message = manage_menu(&database);
                break;
            case 2:
                saved_message = manage_customers(&database);
                break;
            case 4:
                changed_order = manage_order_status(&database);
                break;
        }
        /* A failed save must not display a success message. */
        if (!finish_change()) {
            continue;
        }
        if (saved_message) {
            puts(saved_message);
        }
        if (changed_order) {
            printf("Order #%d status: %s.\n",
                   changed_order->id, order_status_name(changed_order->status));
        }
    }
}

/* Load the database and run the main menu until the user exits. */
int main(int argc, char **argv) {
    int action;
    Customer *customer;
    if (argc > 2) {
        fprintf(stderr, "Usage: %s [database-file]\n", argv[0]);
        return 1;
    }
    /* Explicit paths are untouched; the default lives outside build artifacts. */
    if (argc == 2) {
        database_path = argv[1];
    } else {
        database_path = "data/pizza.db";
#ifdef _WIN32
        if (_mkdir("data") != 0 && errno != EEXIST) {
#else
        if (mkdir("data", 0777) != 0 && errno != EEXIST) {
#endif
            perror("Cannot create data directory");
            return 1;
        }
    }
    if (!storage_load(&database, database_path)) {
        return 1;
    }
    puts("Pizza Ordering System - SOE103 v0.2");
    puts("At ANY input: /back cancels the current operation; /exit quits safely.");
    while (input_command() != INPUT_EXIT) {
        puts("\n1 Register  2 Customer login  3 Manager login  4 View menu  0 Exit");
        action = read_int("> ", 0, 4);
        if (action < 0) {
            input_clear_back();
            continue;
        }
        if (action == 0) {
            break;
        }
        switch (action) {
            case 1:
                begin_change();
                register_customer(&database);
                finish_change();
                break;
            case 2:
                customer = login_customer(&database);
                if (customer) {
                    customer_session(customer);
                }
                break;
            case 3:
                manager_session();
                break;
            case 4:
                show_menu(&database);
                break;
        }
        input_clear_back();
    }
    puts("Goodbye.");
    return 0;
}
