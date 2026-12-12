/* Terminal ordering adapter: collect input, display results, call business rules. */
#include "order_ui.h"
#include "order.h"
#include "menu.h"
#include "menu_ui.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

/* collect_item results: added, cancelled by the customer, or over the amount limit. */
#define ITEM_ADDED 1
#define ITEM_CANCELLED 0
#define ITEM_LIMIT_EXCEEDED -1

/* Print one cart or order row. */
static void print_item(const OrderItem *item) {
    printf("%s / %s / %s | qty %d | unit ", item->choices[0],
        item->choices[1], item->choices[2], item->quantity);
    print_money(item->unit_price);
    printf(" | total ");
    print_money(item->total);
    puts("");
}

/* Return ITEM_ADDED, ITEM_CANCELLED, or ITEM_LIMIT_EXCEEDED. */
static int collect_item(const Database *db, OrderItem *item) {
    int ids[3], kind, id, quantity;
    for (kind = 1; kind <= 3; ++kind) {
        const MenuOption *record;
        /* Show the choices before asking for the option number. */
        show_menu_category(db, kind);
        printf("Select %s (0 cancels the whole cart).\n", menu_category_name(kind));
        for (;;) {
            id = read_int("Option ID: ", 0, MAX_OPTIONS);
            if (id <= 0) {
                return ITEM_CANCELLED;
            }
            if (id > db->option_count) {
                puts("Option not found.");
                continue;
            }
            record = &db->options[id - 1];
            if (!record->active || record->kind != kind) {
                puts("Wrong category or inactive option.");
                continue;
            }
            break;
        }
        ids[kind - 1] = id;
    }
    quantity = read_int("Quantity (1-20, 0 cancels the whole cart): ", 0, MAX_QUANTITY);
    if (quantity <= 0) {
        return ITEM_CANCELLED;
    }
    {
        OrderResult result = order_build_item(db, ids, quantity, item);
        if (result == ORDER_LIMIT_EXCEEDED) return ITEM_LIMIT_EXCEEDED;
        return result == ORDER_OK ? ITEM_ADDED : ITEM_CANCELLED;
    }
}
/* The cart is local to checkout. Removing an item never edits a paid order. */
static int confirm_cart(Order *cart, int balance) {
    while (cart->item_count > 0) {
        int i, action, line;
        puts("\nORDER SUMMARY");
        for (i = 0; i < cart->item_count; ++i) {
            printf("%d. ", i + 1);
            print_item(&cart->items[i]);
        }
        printf("Total: ");
        print_money(cart->total);
        printf(" | Current balance: ");
        print_money(balance);
        puts("");
        if (cart->total > balance) {
            puts("Insufficient balance.");
            if (cart->item_count == 1) {
                puts("Cart cancelled. Deposit money before ordering again.");
                return 0;
            }
            action = read_int("2 Remove item, 0 Cancel whole cart: ", 0, 2);
            if (action <= 0) {
                return 0;
            }
            if (action == 1) {
                continue;
            }
        } else {
            printf("Projected balance: ");
            print_money(balance - cart->total);
            puts("");
            action = read_int("Confirm payment? 1 Yes, 2 Remove item, 0 Cancel whole cart: ", 0, 2);
            if (action <= 0) {
                return 0;
            }
            if (action == 1) {
                return 1;
            }
        }
        line = read_int("Item number to remove (0 Review cart): ", 0, cart->item_count);
        if (line < 0) {
            return 0;
        }
        if (line == 0) {
            continue;
        }
        (void)order_cart_remove(cart, line - 1);
    }
    puts("Cart is empty. No order placed.");
    return 0;
}

/* Collect cart rows, confirm payment, then append one paid order. */
int place_order(Database *db, Customer *customer) {
    Order order = {0};
    int more, order_id;
    char created[TEXT_LEN];
    time_t now;
    struct tm *local;
    if (db->order_count == MAX_ORDERS) {
        puts("Order capacity reached.");
        return 0;
    }
    puts("Price per pizza = crust + size + topping (currency units).");
    do {
        OrderItem item = {0};
        int collected;
        OrderResult added = ORDER_INVALID;
        printf("\nCart item %d of %d\n", order.item_count + 1, MAX_ITEMS);
        collected = collect_item(db, &item);
        if (collected == ITEM_CANCELLED) {
            return 0;
        }
        if (collected == ITEM_ADDED) added = order_cart_add(&order, &item);
        /* A failed new item must not throw away the rows already chosen. */
        if (collected == ITEM_LIMIT_EXCEEDED || added == ORDER_LIMIT_EXCEEDED) {
            puts("Order total exceeds supported limit.");
            if (order.item_count == 0) {
                return 0;
            }
            puts("The new item was not added; your existing cart is kept.");
            break;
        }
        if (added != ORDER_OK) return 0;
        if (order.item_count == MAX_ITEMS) {
            puts("Cart is full; proceeding to checkout.");
            break;
        }
        more = read_int("Add another pizza combination? 1 Yes, 0 Checkout: ", 0, 1);
        if (more < 0) {
            return 0;
        }
    } while (more == 1);
    if (!confirm_cart(&order, customer->balance)) {
        return 0;
    }
    now = time(NULL);
    local = localtime(&now);
    if (!local || !strftime(created, TEXT_LEN, "%Y-%m-%d %H:%M:%S", local)) {
        puts("Cannot determine order time.");
        return 0;
    }
    /* main.c saves the new order and changed balance in one database copy. */
    if (!order_checkout(db, customer->id, &order, created, &order_id)) return 0;
    return order_id;
}

/* Print paid orders that belong to one customer. */
void order_history(const Database *db, int customer_id) {
    int cursor = 0, j, count = 0;
    const Order *record;
    while ((record = order_next_for_customer(db, customer_id, &cursor)) != NULL) {
        printf("#%d | %s | %s | order total ", record->id, record->created, order_status_name(record->status));
        print_money(record->total);
        puts("");
        for (j = 0; j < record->item_count; j++) {
            print_item(&record->items[j]);
        }
        ++count;
    }
    if (!count) {
        puts("No orders yet.");
    }
}

/* Advance one paid order to the next preparation stage. */
const Order *manage_order_status(Database *db) {
    int i, id, next;
    Order *record;
    if (!db->order_count) {
        puts("No orders yet.");
        return NULL;
    }
    for (i = 0; i < db->order_count; ++i)
        printf("#%d | account %d | %s | %s\n", db->orders[i].id,
            db->orders[i].customer_id, db->orders[i].created, order_status_name(db->orders[i].status));
    id = read_int("Order ID (0 Back): ", 0, db->order_count);
    if (id <= 0) {
        return NULL;
    }
    record = &db->orders[id - 1];
    if (record->status == 2) {
        puts("Order already completed; history is retained.");
        return NULL;
    }
    printf("Next status: %s\n", order_status_name(record->status + 1));
    next = read_int("Confirm status update? 1 Yes, 0 No: ", 0, 1);
    if (next != 1) {
        return NULL;
    }
    /* main.c saves this change before it prints the new status. */
    return order_advance_status(db, id);
}
