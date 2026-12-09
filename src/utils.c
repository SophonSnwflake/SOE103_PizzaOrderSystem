#include "pizza.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>

static int command;
int input_command(void) { return command; }
void input_clear_back(void) { if (command == 1) command = 0; }

int read_text(const char *prompt, char *out, int capacity) {
    int ch;
    if (command) return 0;
    for (;;) {
        printf("%s[/back cancel, /exit quit] ", prompt);
        fflush(stdout);
        if (!fgets(out, capacity, stdin)) { command = 2; return 0; }
        if (!strchr(out, '\n') && !feof(stdin)) {
            while ((ch = getchar()) != '\n' && ch != EOF) {}
            puts("Input too long. Try again.");
            continue;
        }
        out[strcspn(out, "\r\n")] = '\0';
        if (!strcmp(out, "/back") || !strcmp(out, "/exit")) {
            command = !strcmp(out, "/back") ? 1 : 2;
            puts(command == 1 ? "Operation cancelled." : "Exit requested; unfinished operation discarded.");
            return 0;
        }
        if (out[0]) return 1;
        puts("Input cannot be empty.");
    }
}

/* [3] Require visible content when collecting customer and menu names. */
int read_name(const char *prompt, char *out) {
    while (read_text(prompt, out, TEXT_LEN)) {
        if (out[strspn(out, " \t\r\n\v\f")]) return 1;
        puts("Name cannot contain only whitespace.");
    }
    return 0;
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

int read_phone(const char *prompt, char *out) {
    while (read_text(prompt, out, TEXT_LEN)) {
        int i = out[0] == '+' ? 1 : 0, digits = 0, valid = 1;
        for (; out[i]; ++i) {
            if (!isdigit((unsigned char)out[i])) { valid = 0; break; }
            ++digits;
        }
        if (valid && digits >= 7 && digits <= 15) return 1;
        puts("Telephone must have 7-15 digits, optionally starting with +.");
    }
    return 0;
}
int date_valid(const char *s) {
    static const int days[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    int i, y, m, d, limit;
    if (strlen(s) != 10 || s[4] != '-' || s[7] != '-') return 0;
    for (i = 0; i < 10; ++i)
        if (i != 4 && i != 7 && !isdigit((unsigned char)s[i])) return 0;
    y = (s[0]-'0')*1000 + (s[1]-'0')*100 + (s[2]-'0')*10 + s[3]-'0';
    m = (s[5]-'0')*10 + s[6]-'0'; d = (s[8]-'0')*10 + s[9]-'0';
    if (y < 1 || m < 1 || m > 12) return 0;
    limit = days[m] + (m == 2 && y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
    return d >= 1 && d <= limit;
}
int read_date(const char *prompt, char *out) {
    while (read_text(prompt, out, TEXT_LEN)) {
        if (date_valid(out)) return 1;
        puts("Enter a real calendar date as YYYY-MM-DD.");
    }
    return 0;
}
