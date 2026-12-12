#ifndef PIZZA_H
#define PIZZA_H

/* Shared data types, capacity limits, and public function declarations. */

#define MAX_CUSTOMERS 100
#define MAX_OPTIONS 64
#define MAX_ORDERS 1000
#define MAX_ITEMS 10
#define MAX_QUANTITY 20
#define TEXT_LEN 64
#define MONEY_LIMIT 100000000

/* Results remembered by the input functions. */
#define INPUT_NORMAL 0
#define INPUT_BACK 1
#define INPUT_EXIT 2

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

/* Input helpers. read_text, read_name, read_phone and read_date return 1 on
   success; read_int and read_money return -1 when the user cancels or input ends. */
int read_text(const char *prompt, char *out, int capacity);
int read_name(const char *prompt, char *out);
int read_int(const char *prompt, int low, int high);
int read_money(const char *prompt, int minimum);
int read_phone(const char *prompt, char *out);
int date_valid(const char *date);
int read_date(const char *prompt, char *out);

/* Cancellation state shared by the input helpers and the menus.
   0 = normal, 1 = /back, 2 = /exit or EOF. */
int input_command(void);
void input_clear_back(void);

/* Formatting and default data. */
void print_money(int cents);
void defaults(Database *db);

/* Whole-database persistence and validation. */
int storage_load(Database *db, const char *path);
int storage_save(const Database *db, const char *path);
int database_valid(const Database *db);

/* Customer lookup and account operations. */
Customer *find_customer(Database *db, int id);
/* The input functions check the name and phone before this function is called. */
int update_customer_profile(Customer *customer, const char *name, const char *phone);
/* Only an active account with a zero balance can be removed. */
int customer_can_be_removed(const Customer *customer);
void register_customer(Database *db);
Customer *login_customer(Database *db);
/* The caller saves the change before showing the returned message. */
const char *manage_customers(Database *db);
const char *edit_profile(Customer *customer);
void change_password(Customer *customer);

/* Menu display and manager menu operations. */
const char *menu_category_name(int kind);
void show_menu_category(const Database *db, int kind);
void show_menu(const Database *db);
/* Name and price are validated by the CLI before updating the option. */
int update_menu_option(MenuOption *option, const char *name, int price);
/* Return 1 if another active option remains in the same category. */
int menu_can_take_off_sale(const Database *db, const MenuOption *option);
const char *manage_menu(Database *db);

typedef struct {
    int order_count, pizzas, sold_by_option[MAX_OPTIONS];
    long long revenue;
} SalesSummary;

/* Pricing, checkout, history, status and sales reporting. */
/* Prices are in cents. Outputs are set only on success. */
int price_item(const int prices[3], int quantity, int *unit_price, int *subtotal);
/* An empty start date selects all paid orders. Otherwise both dates are inclusive. */
SalesSummary summarize_sales(const Database *db, const char *start, const char *end);
void deposit(Customer *customer);
/* Return the new order ID, or 0 if the user did not confirm payment. */
int place_order(Database *db, Customer *customer);
void order_history(const Database *db, int customer_id);
const char *order_status_name(int status);
const Order *manage_order_status(Database *db);
void sales_statistics(const Database *db);
#endif
