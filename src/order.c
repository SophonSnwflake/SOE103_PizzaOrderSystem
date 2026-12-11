/* Customer ordering: cart collection, checkout, deposits, history, and status. */
#include "pizza.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

/* collect_item results: added, cancelled by the customer, or over the amount limit. */
#define ITEM_ADDED 1
#define ITEM_CANCELLED 0
#define ITEM_LIMIT_EXCEEDED -1

/* Return the display name for a preparation status. */
const char *order_status_name(int status) {
    static const char *names[] = {"Pending", "Preparing", "Completed"};
    return names[status];
}

/* Print one cart or order row. */
static void print_item(const OrderItem *item) {
    printf("%s / %s / %s | qty %d | unit ", item->choices[0],
        item->choices[1], item->choices[2], item->quantity);
    print_money(item->unit_price);
    printf(" | total ");
    print_money(item->total);
    puts("");
}

/* Add a validated amount to the customer's balance. */
void deposit(Customer *customer) {
    int amount = read_money("Deposit amount: ", 1);
    if (amount < 0) {
        return;
    }
    if (amount > MONEY_LIMIT - customer->balance) {
        puts("Balance limit exceeded.");
        return;
    }
    customer->balance += amount;
}

/* Return ITEM_ADDED, ITEM_CANCELLED, or ITEM_LIMIT_EXCEEDED. */
static int collect_item(const Database *db, OrderItem *item) {
    int prices[3], kind, id;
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
        prices[kind - 1] = record->price;
        item->option_ids[kind - 1] = id;
        strcpy(item->choices[kind - 1], record->name);
    }
    item->quantity = read_int("Quantity (1-20, 0 cancels the whole cart): ", 0, MAX_QUANTITY);
    if (item->quantity <= 0) {
        return ITEM_CANCELLED;
    }
    if (!price_item(prices, item->quantity, &item->unit_price, &item->total)) {
        return ITEM_LIMIT_EXCEEDED;
    }
    return ITEM_ADDED;
}
/* index refers to an existing row in the unpaid cart. */
static void remove_cart_item(Order *cart, int index) {
    int i;
    cart->total -= cart->items[index].total;
    for (i = index; i < cart->item_count - 1; i++) {
        cart->items[i] = cart->items[i + 1];
    }
    --cart->item_count;
    /* The database writes the entire fixed-size array, including unused rows. */
    memset(&cart->items[cart->item_count], 0, sizeof cart->items[0]);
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
        remove_cart_item(cart, line - 1);
    }
    puts("Cart is empty. No order placed.");
    return 0;
}

/* Collect cart rows, confirm payment, then append one paid order. */
int place_order(Database *db, Customer *customer) {
    Order order = {0};
    int more;
    time_t now;
    struct tm *local;
    if (db->order_count == MAX_ORDERS) {
        puts("Order capacity reached.");
        return 0;
    }
    puts("Price per pizza = crust + size + topping (currency units).");
    do {
        OrderItem *item = &order.items[order.item_count];
        int collected;
        printf("\nCart item %d of %d\n", order.item_count + 1, MAX_ITEMS);
        collected = collect_item(db, item);
        if (collected == ITEM_CANCELLED) {
            return 0;
        }
        /* A failed new item must not throw away the rows already chosen. */
        if (collected == ITEM_LIMIT_EXCEEDED || item->total > MONEY_LIMIT - order.total) {
            puts("Order total exceeds supported limit.");
            if (order.item_count == 0) {
                return 0;
            }
            puts("The new item was not added; your existing cart is kept.");
            /* Do not leave the abandoned row in the saved order. */
            memset(&order.items[order.item_count], 0, sizeof order.items[0]);
            break;
        }
        order.total += item->total;
        ++order.item_count;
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
    if (!local || !strftime(order.created, TEXT_LEN, "%Y-%m-%d %H:%M:%S", local)) {
        puts("Cannot determine order time.");
        return 0;
    }
    order.id = db->order_count + 1;
    order.customer_id = customer->id;
    order.status = 0;
    /* main.c saves the new order and the changed balance in one database copy. */
    customer->balance -= order.total;
    db->orders[db->order_count++] = order;
    return order.id;
}

/* Print paid orders that belong to one customer. */
void order_history(const Database *db, int customer_id) {
    int i, j, count = 0;
    for (i = 0; i < db->order_count; ++i) {
        const Order *record = &db->orders[i];
        if (record->customer_id != customer_id) {
            continue;
        }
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
    ++record->status;
    /* main.c saves this change before it prints the new status. */
    return record;
}
