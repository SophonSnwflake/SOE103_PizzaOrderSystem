#include "pizza.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static const char *status_name(int status) {
    static const char *names[] = {"Pending", "Preparing", "Completed"};
    return names[status];
}
static void print_item(const OrderItem *item) {
    printf("%s / %s / %s | qty %d | unit ", item->choices[0],
        item->choices[1], item->choices[2], item->quantity);
    print_money(item->unit_price); printf(" | total "); print_money(item->total); puts("");
}
void deposit(Customer *c) {
    int amount = read_money("Deposit amount: ", 1);
    if (amount < 0) return;
    if (amount > MONEY_LIMIT - c->balance) { puts("Balance limit exceeded."); return; }
    c->balance += amount;
    printf("Balance: "); print_money(c->balance); puts("");
}
static int collect_item(Database *db, OrderItem *item) {
    int kind, id;
    for (kind = 1; kind <= 3; ++kind) {
        MenuOption *o;
        for (;;) {
            printf("Select category %d (0 cancels the whole cart).\n", kind);
            id = read_int("Option ID: ", 0, MAX_OPTIONS);
            if (id <= 0) return 0;
            if (id > db->option_count) { puts("Option not found."); continue; }
            o = &db->options[id - 1];
            if (!o->active || o->kind != kind) { puts("Wrong category or inactive option."); continue; }
            break;
        }
        if (o->price > MONEY_LIMIT - item->unit_price) {
            puts("Price exceeds supported limit."); return 0;
        }
        item->unit_price += o->price;
        item->option_ids[kind - 1] = id;
        strcpy(item->choices[kind - 1], o->name);
    }
    item->quantity = read_int("Quantity (1-20, 0 cancels the whole cart): ", 0, 20);
    if (item->quantity <= 0) return 0;
    if (item->unit_price > MONEY_LIMIT / item->quantity) {
        puts("Order total exceeds supported limit."); return 0;
    }
    item->total = item->unit_price * item->quantity;
    return 1;
}
void place_order(Database *db, Customer *c) {
    Order order = {0};
    int more, i;
    time_t now;
    struct tm *local;
    if (db->order_count == MAX_ORDERS) { puts("Order capacity reached."); return; }
    do {
        OrderItem *item = &order.items[order.item_count];
        show_menu(db);
        printf("\nCart item %d of %d\n", order.item_count + 1, MAX_ITEMS);
        if (!collect_item(db, item)) return;
        if (item->total > MONEY_LIMIT - order.total) {
            puts("Order total exceeds supported limit."); return;
        }
        order.total += item->total;
        ++order.item_count;
        if (order.item_count == MAX_ITEMS) {
            puts("Cart is full; proceeding to checkout."); break;
        }
        more = read_int("Add another pizza combination? 1 Yes, 0 Checkout: ", 0, 1);
        if (more < 0) return;
    } while (more == 1);
    puts("\nORDER SUMMARY");
    for (i = 0; i < order.item_count; ++i) {
        printf("%d. ", i + 1); print_item(&order.items[i]);
    }
    printf("Total: "); print_money(order.total);
    printf(" | Current balance: "); print_money(c->balance); puts("");
    if (order.total > c->balance) { puts("Insufficient balance. Deposit money first."); return; }
    printf("Balance after payment: "); print_money(c->balance - order.total); puts("");
    if (read_int("Confirm payment? 1 Yes, 0 Cancel whole cart: ", 0, 1) != 1) return;
    now = time(NULL); local = localtime(&now);
    if (!local || !strftime(order.created, TEXT_LEN, "%Y-%m-%d %H:%M:%S", local)) {
        puts("Cannot determine order time."); return;
    }
    order.id = db->order_count + 1;
    order.customer_id = c->id;
    order.status = 0;
    /* Balance and every cart item are committed together by the caller. */
    c->balance -= order.total;
    db->orders[db->order_count++] = order;
    printf("Order #%d paid. Status: Pending.\n", order.id);
}
void order_history(const Database *db, int customer_id) {
    int i, j, count = 0;
    for (i = 0; i < db->order_count; ++i) {
        const Order *o = &db->orders[i];
        if (o->customer_id != customer_id) continue;
        printf("#%d | %s | %s | order total ", o->id, o->created, status_name(o->status));
        print_money(o->total); puts("");
        for (j = 0; j < o->item_count; ++j) print_item(&o->items[j]);
        ++count;
    }
    if (!count) puts("No orders yet.");
}
void manage_order_status(Database *db) {
    int i, id, next;
    Order *o;
    if (!db->order_count) { puts("No orders yet."); return; }
    for (i = 0; i < db->order_count; ++i)
        printf("#%d | account %d | %s | %s\n", db->orders[i].id,
            db->orders[i].customer_id, db->orders[i].created, status_name(db->orders[i].status));
    id = read_int("Order ID (0 Back): ", 0, db->order_count);
    if (id <= 0) return;
    o = &db->orders[id - 1];
    if (o->status == 2) { puts("Order already completed; history is retained."); return; }
    printf("Next status: %s\n", status_name(o->status + 1));
    next = read_int("Confirm status update? 1 Yes, 0 No: ", 0, 1);
    if (next != 1) return;
    ++o->status;
    printf("Order #%d status: %s.\n", o->id, status_name(o->status));
}
