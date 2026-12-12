/** @file order_ui.c
 * @brief Terminal input and display for orders.
 */
#include "order_ui.h"
#include "order.h"
#include "menu.h"
#include "menu_ui.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

/* Results from collecting one new cart row. */
#define ITEM_ADDED 1
#define ITEM_CANCELLED 0
#define ITEM_LIMIT_EXCEEDED -1

static void printItem(const OrderItem *item)
{
    printf("%s / %s / %s | qty %d | unit ", item->choices[0],
        item->choices[1], item->choices[2], item->quantity);
    Output_PrintMoney(item->unit_price);
    printf(" | total ");
    Output_PrintMoney(item->total);
    puts("");
}

/* Ask for the three choices and quantity, then let the business code make a row. */
static int collectItem(const Database *db, OrderItem *item)
{
    int selectedIds[3];
    int category;
    int optionId;
    int quantity;
    OrderResult result;

    for (category = 1; category <= 3; category++) {
        const MenuOption *option;

        MenuUi_ShowCategory(db, category);
        printf("Select %s (0 cancels the whole cart).\n", Menu_GetCategoryName(category));
        for (;;) {
            optionId = Input_ReadInt("Option ID: ", 0, MAX_OPTIONS);
            if (optionId <= 0) {
                return ITEM_CANCELLED;
            }
            if (optionId > db->option_count) {
                puts("Option not found.");
                continue;
            }
            option = &db->options[optionId - 1];
            if (option->active == 0) {
                puts("Wrong category or inactive option.");
                continue;
            }
            if (option->kind != category) {
                puts("Wrong category or inactive option.");
                continue;
            }
            break;
        }
        selectedIds[category - 1] = optionId;
    }

    quantity = Input_ReadInt("Quantity (1-20, 0 cancels the whole cart): ", 0, MAX_QUANTITY);
    if (quantity <= 0) {
        return ITEM_CANCELLED;
    }
    result = Order_BuildItem(db, selectedIds, quantity, item);
    if (result == ORDER_LIMIT_EXCEEDED) {
        return ITEM_LIMIT_EXCEEDED;
    }
    if (result == ORDER_OK) {
        return ITEM_ADDED;
    }
    return ITEM_CANCELLED;
}

/* The customer can remove rows until the remaining cart is affordable. */
static int confirmCart(Order *cart, int balance)
{
    while (cart->item_count > 0) {
        int row;
        int action;
        int lineNumber;

        puts("\nORDER SUMMARY");
        for (row = 0; row < cart->item_count; row++) {
            printf("%d. ", row + 1);
            printItem(&cart->items[row]);
        }
        printf("Total: ");
        Output_PrintMoney(cart->total);
        printf(" | Current balance: ");
        Output_PrintMoney(balance);
        puts("");

        if (cart->total > balance) {
            puts("Insufficient balance.");
            if (cart->item_count == 1) {
                puts("Cart cancelled. Deposit money before ordering again.");
                return 0;
            }
            action = Input_ReadInt("2 Remove item, 0 Cancel whole cart: ", 0, 2);
            if (action <= 0) {
                return 0;
            }
            if (action == 1) {
                continue;
            }
        } else {
            printf("Projected balance: ");
            Output_PrintMoney(balance - cart->total);
            puts("");
            action = Input_ReadInt("Confirm payment? 1 Yes, 2 Remove item, 0 Cancel whole cart: ", 0, 2);
            if (action <= 0) {
                return 0;
            }
            if (action == 1) {
                return 1;
            }
        }

        lineNumber = Input_ReadInt("Item number to remove (0 Review cart): ", 0, cart->item_count);
        if (lineNumber < 0) {
            return 0;
        }
        if (lineNumber == 0) {
            continue;
        }
        /* Displayed line numbers start at one; array indexes start at zero. */
        Order_RemoveCartItem(cart, lineNumber - 1);
    }
    puts("Cart is empty. No order placed.");
    return 0;
}

int OrderUi_PlaceOrder(Database *db, Customer *customer)
{
    Order cart = {0};
    int addAnother;
    int newOrderId;
    char created[TEXT_LEN];
    time_t now;
    struct tm *localTime;

    if (db->order_count == MAX_ORDERS) {
        puts("Order capacity reached.");
        return 0;
    }
    puts("Price per pizza = crust + size + topping (currency units).");
    do {
        OrderItem item = {0};
        int collectResult;
        OrderResult cartResult = ORDER_INVALID;

        printf("\nCart item %d of %d\n", cart.item_count + 1, MAX_ITEMS);
        collectResult = collectItem(db, &item);
        if (collectResult == ITEM_CANCELLED) {
            return 0;
        }
        if (collectResult == ITEM_ADDED) {
            cartResult = Order_AddCartItem(&cart, &item);
        } else if (collectResult == ITEM_LIMIT_EXCEEDED) {
            cartResult = ORDER_LIMIT_EXCEEDED;
        }

        /* Reject the new row, but keep any rows that were already in the cart. */
        if (cartResult == ORDER_LIMIT_EXCEEDED) {
            puts("Order total exceeds supported limit.");
            if (cart.item_count == 0) {
                return 0;
            }
            puts("The new item was not added; your existing cart is kept.");
            break;
        }
        if (cartResult != ORDER_OK) {
            return 0;
        }
        if (cart.item_count == MAX_ITEMS) {
            puts("Cart is full; proceeding to checkout.");
            break;
        }
        addAnother = Input_ReadInt("Add another pizza combination? 1 Yes, 0 Checkout: ", 0, 1);
        if (addAnother < 0) {
            return 0;
        }
    } while (addAnother == 1);

    if (confirmCart(&cart, customer->balance) == 0) {
        return 0;
    }
    now = time(NULL);
    localTime = localtime(&now);
    if (localTime == NULL) {
        puts("Cannot determine order time.");
        return 0;
    }
    if (strftime(created, TEXT_LEN, "%Y-%m-%d %H:%M:%S", localTime) == 0) {
        puts("Cannot determine order time.");
        return 0;
    }

    /* main.c will save the new order and changed balance in one database snapshot. */
    if (Order_Checkout(db, customer->id, &cart, created, &newOrderId) == 0) {
        return 0;
    }
    return newOrderId;
}

void OrderUi_ShowHistory(const Database *db, int customerId)
{
    int cursor = 0;
    int row;
    int orderCount = 0;
    const Order *record;

    record = Order_FindNextForCustomer(db, customerId, &cursor);
    while (record != NULL) {
        printf("#%d | %s | %s | order total ", record->id, record->created, Order_GetStatusName(record->status));
        Output_PrintMoney(record->total);
        puts("");
        for (row = 0; row < record->item_count; row++) {
            printItem(&record->items[row]);
        }
        orderCount = orderCount + 1;
        record = Order_FindNextForCustomer(db, customerId, &cursor);
    }
    if (orderCount == 0) {
        puts("No orders yet.");
    }
}

const Order *OrderUi_ManageStatus(Database *db)
{
    int orderIndex;
    int orderId;
    int confirmed;
    Order *selectedOrder;

    if (db->order_count == 0) {
        puts("No orders yet.");
        return NULL;
    }
    for (orderIndex = 0; orderIndex < db->order_count; orderIndex++) {
        printf("#%d | account %d | %s | %s\n", db->orders[orderIndex].id,
            db->orders[orderIndex].customer_id, db->orders[orderIndex].created,
            Order_GetStatusName(db->orders[orderIndex].status));
    }
    orderId = Input_ReadInt("Order ID (0 Back): ", 0, db->order_count);
    if (orderId <= 0) {
        return NULL;
    }
    selectedOrder = &db->orders[orderId - 1];
    if (selectedOrder->status == 2) {
        puts("Order already completed; history is retained.");
        return NULL;
    }
    printf("Next status: %s\n", Order_GetStatusName(selectedOrder->status + 1));
    confirmed = Input_ReadInt("Confirm status update? 1 Yes, 0 No: ", 0, 1);
    if (confirmed != 1) {
        return NULL;
    }
    /* main.c saves this change before it prints the new status. */
    return Order_AdvanceStatus(db, orderId);
}
