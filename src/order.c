#include "pizza.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

void deposit(Customer *c) {
    int amount = read_money("Deposit amount: ", 1);
    if (amount < 0) return;
    if (amount > MONEY_LIMIT - c->balance) { puts("Balance limit exceeded."); return; }
    c->balance += amount;
    printf("Balance: "); print_money(c->balance); puts("");
}
void place_order(Database *db, Customer *c) {
    Order order = {0};
    int kind, id;
    time_t now;
    struct tm *local;
    if (db->order_count == MAX_ORDERS) { puts("Order capacity reached."); return; }
    show_menu(db);
    for (kind = 1; kind <= 3; ++kind) {
        MenuOption *o;
        for (;;) {
            printf("Select category %d (0 cancels).\n", kind);
            id = read_int("Option ID: ", 0, MAX_OPTIONS);
            if (id <= 0) return;
            if (id > db->option_count) { puts("Option not found."); continue; }
            o = &db->options[id - 1];
            if (!o->active || o->kind != kind) { puts("Wrong category or inactive option."); continue; }
            break;
        }
        if (o->price > MONEY_LIMIT - order.unit_price) {
            puts("Price exceeds supported limit."); return;
        }
        order.unit_price += o->price;
        order.option_ids[kind - 1] = id;
        strcpy(order.choices[kind - 1], o->name);
    }
    order.quantity = read_int("Quantity (1-20, 0 cancels): ", 0, 20);
    if (order.quantity <= 0) return;
    if (order.unit_price > MONEY_LIMIT / order.quantity) {
        puts("Order total exceeds supported limit."); return;
    }
    order.total = order.unit_price * order.quantity;
    printf("Total: "); print_money(order.total); puts("");
    if (order.total > c->balance) { puts("Insufficient balance. Deposit money first."); return; }
    if (read_int("Confirm payment? 1 Yes, 0 No: ", 0, 1) != 1) return;
    now = time(NULL); local = localtime(&now);
    if (!local || !strftime(order.created, TEXT_LEN, "%Y-%m-%d %H:%M:%S", local)) {
        puts("Cannot determine order time."); return;
    }
    order.id = db->order_count + 1;
    order.customer_id = c->id;
    /* The caller persists balance and order together as one database snapshot. */
    c->balance -= order.total;
    db->orders[db->order_count++] = order;
    printf("Order #%d paid.\n", order.id);
}
void order_history(const Database *db, int customer_id) {
    int i, count = 0;
    for (i = 0; i < db->order_count; ++i) {
        const Order *o = &db->orders[i];
        if (o->customer_id != customer_id) continue;
        printf("#%d | %s | %s / %s / %s | qty %d | unit ", o->id,
            o->created, o->choices[0], o->choices[1], o->choices[2], o->quantity);
        print_money(o->unit_price); printf(" | total "); print_money(o->total); puts("");
        ++count;
    }
    if (!count) puts("No orders yet.");
}
