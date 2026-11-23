#ifndef PIZZA_H
#define PIZZA_H

#define MAX_CUSTOMERS 100
#define MAX_OPTIONS 64
#define MAX_ORDERS 1000
#define MAX_ITEMS 10
#define TEXT_LEN 64
#define MONEY_LIMIT 100000000

/* Money is stored as integer cents, never floating-point values. */
typedef struct {
    int id, active, balance;
    char name[TEXT_LEN], phone[TEXT_LEN], password[TEXT_LEN];
} Customer;
typedef struct {
    int id, active, kind, price; /* 1 = crust, 2 = size, 3 = topping */
    char name[TEXT_LEN];
} MenuOption;
typedef struct {
    int quantity, unit_price, total;
    int option_ids[3];
    char choices[3][TEXT_LEN]; /* Snapshot: menu edits must not rewrite history. */
} OrderItem;
typedef struct {
    int id, customer_id, item_count, total;
    int status; /* 0 = pending, 1 = preparing, 2 = completed */
    char created[TEXT_LEN];
    OrderItem items[MAX_ITEMS];
} Order;
typedef struct {
    unsigned int version;
    int customer_count, option_count, order_count;
    Customer customers[MAX_CUSTOMERS];
    MenuOption options[MAX_OPTIONS];
    Order orders[MAX_ORDERS];
} Database;

int read_text(const char *prompt, char *out, int capacity);
int read_int(const char *prompt, int low, int high);
int read_money(const char *prompt, int minimum);
int read_phone(const char *prompt, char *out);
int date_valid(const char *date);
int read_date(const char *prompt, char *out);
/* 0 = normal, 1 = /back, 2 = /exit or EOF. */
int input_command(void);
void input_clear_back(void);
void print_money(int cents);
void defaults(Database *db);
int storage_load(Database *db, const char *path);
int storage_save(const Database *db, const char *path);
int database_valid(const Database *db);
Customer *find_customer(Database *db, int id);
void register_customer(Database *db);
Customer *login_customer(Database *db);
void manage_customers(Database *db);
void edit_profile(Customer *customer);
void change_password(Customer *customer);
void show_menu(const Database *db);
void manage_menu(Database *db);
void deposit(Customer *customer);
void place_order(Database *db, Customer *customer);
void order_history(const Database *db, int customer_id);
void manage_order_status(Database *db);
void sales_statistics(const Database *db);
#endif
