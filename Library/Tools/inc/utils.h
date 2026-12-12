#ifndef SOE_UTILS_H
#define SOE_UTILS_H
#include "pizza_config.h"
#define INPUT_NORMAL 0
#define INPUT_BACK 1
#define INPUT_EXIT 2
int read_text(const char *prompt, char *out, int capacity);
int read_name(const char *prompt, char *out);
int read_int(const char *prompt, int low, int high);
int read_money(const char *prompt, int minimum);
int read_phone(const char *prompt, char *out);
int read_date(const char *prompt, char *out);
int input_command(void);
void input_clear_back(void);
void print_money(int cents);
#endif
