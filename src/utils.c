#include "pizza.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>

int read_text(const char *prompt, char *out, int capacity) {
    int ch;
    for (;;) {
        printf("%s", prompt);
        if (!fgets(out, capacity, stdin)) return 0;
        if (!strchr(out, '\n') && !feof(stdin)) {
            while ((ch = getchar()) != '\n' && ch != EOF) {}
            puts("Input too long. Try again.");
            continue;
        }
        out[strcspn(out, "\r\n")] = '\0';
        if (out[0]) return 1;
        puts("Input cannot be empty.");
    }
}
int read_int(const char *prompt, int low, int high) {
    char line[128], *end;
    long value;
    while (read_text(prompt, line, sizeof line)) {
        errno = 0;
        value = strtol(line, &end, 10);
        if (!errno && end != line && !*end && value >= low && value <= high)
            return (int)value;
        printf("Enter a whole number from %d to %d.\n", low, high);
    }
    return -1; /* EOF propagates back to main; it never creates a transaction. */
}
int read_money(const char *prompt, int minimum) {
    char line[128];
    while (read_text(prompt, line, sizeof line)) {
        long amount = 0;
        int i = 0, decimals = 0, valid = 1;
        if (!isdigit((unsigned char)line[0])) valid = 0;
        while (isdigit((unsigned char)line[i])) {
            amount = amount * 10 + line[i++] - '0';
            if (amount > MONEY_LIMIT / 100) { valid = 0; break; }
        }
        amount *= 100;
        if (valid && line[i] == '.') {
            ++i;
            while (isdigit((unsigned char)line[i]) && decimals < 2) {
                amount += (line[i++] - '0') * (decimals == 0 ? 10 : 1);
                ++decimals;
            }
            if (!decimals) valid = 0;
        }
        if (valid && !line[i] && amount >= minimum && amount <= MONEY_LIMIT)
            return (int)amount;
        puts("Enter a valid amount with at most two decimal places.");
    }
    return -1;
}
void print_money(int cents) { printf("%d.%02d", cents / 100, cents % 100); }
