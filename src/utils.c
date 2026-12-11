/* Input parsing, cancellation commands, money and date validation. */
#include "pizza.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>

/* Remember why an input function stopped, so the menu knows what to do next. */
static int input_state = INPUT_NORMAL;

/* Return the cancellation state left by the last input function. */
int input_command(void) {
    return input_state;
}

/* Clear /back after the menu handles it; /exit stays set for the main loop. */
void input_clear_back(void) {
    if (input_state == INPUT_BACK) {
        input_state = INPUT_NORMAL;
    }
}

/* Return 1 for text, or 0 when the user cancels or input ends. */
int read_text(const char *prompt, char *out, int capacity) {
    int ch;

    if (input_state != INPUT_NORMAL) {
        return 0;
    }

    for (;;) {
        printf("%s[/back cancel, /exit quit] ", prompt);
        fflush(stdout);

        if (fgets(out, capacity, stdin) == NULL) {
            input_state = INPUT_EXIT;
            return 0;
        }

        /* Discard the rest of an overlong line before asking again. */
        if (strchr(out, '\n') == NULL && !feof(stdin)) {
            while ((ch = getchar()) != '\n' && ch != EOF) {
                /* Keep reading until the line ends. */
            }
            puts("Input too long. Try again.");
            continue;
        }

        out[strcspn(out, "\r\n")] = '\0';
        if (strcmp(out, "/back") == 0) {
            input_state = INPUT_BACK;
            puts("Operation cancelled.");
            return 0;
        }
        if (strcmp(out, "/exit") == 0) {
            input_state = INPUT_EXIT;
            puts("Exit requested; unfinished operation discarded.");
            return 0;
        }
        if (out[0] != '\0') {
            return 1;
        }
        puts("Input cannot be empty.");
    }
}

/* Accept text only if it contains a non-whitespace character. */
int read_name(const char *prompt, char *out) {
    while (read_text(prompt, out, TEXT_LEN)) {
        /* Skip whitespace and check whether any other character remains. */
        if (out[strspn(out, " \t\r\n\v\f")] != '\0') {
            return 1;
        }
        puts("Name cannot contain only whitespace.");
    }
    return 0;
}

/* Read a whole number in the inclusive range [low, high]. */
int read_int(const char *prompt, int low, int high) {
    char line[128];
    char *end;
    long value;

    while (read_text(prompt, line, sizeof line)) {
        errno = 0;
        value = strtol(line, &end, 10);

        /* The whole input must be a number, and it must fit the allowed range. */
        if (errno == 0 && end != line && *end == '\0' && value >= low && value <= high) {
            return (int)value;
        }
        printf("Enter a whole number from %d to %d.\n", low, high);
    }
    return -1;
}

/* Read a non-negative amount with at most two decimals and return cents. */
int read_money(const char *prompt, int minimum) {
    char line[128];

    while (read_text(prompt, line, sizeof line)) {
        long amount = 0;
        int i = 0;
        int decimals = 0;
        int valid = 1;

        if (!isdigit((unsigned char)line[0])) {
            valid = 0;
        }

        /* First read whole currency units, then convert them to cents. */
        while (isdigit((unsigned char)line[i])) {
            amount = amount * 10 + line[i] - '0';
            i++;
            if (amount > MONEY_LIMIT / 100) {
                valid = 0;
                break;
            }
        }
        amount *= 100;

        if (valid && line[i] == '.') {
            i++;
            while (isdigit((unsigned char)line[i]) && decimals < 2) {
                if (decimals == 0) {
                    amount += (line[i] - '0') * 10;
                } else {
                    amount += line[i] - '0';
                }
                i++;
                decimals++;
            }
            if (decimals == 0) {
                valid = 0;
            }
        }

        if (valid && line[i] == '\0' && amount >= minimum && amount <= MONEY_LIMIT) {
            return (int)amount;
        }
        puts("Enter a valid amount with at most two decimal places.");
    }
    return -1;
}

/* Print integer cents with exactly two decimal places. */
void print_money(int cents) {
    printf("%d.%02d", cents / 100, cents % 100);
}

/* Accept 7-15 digits, optionally prefixed by '+'. */
int read_phone(const char *prompt, char *out) {
    while (read_text(prompt, out, TEXT_LEN)) {
        int i = 0;
        int digits = 0;
        int valid = 1;

        if (out[0] == '+') {
            i = 1;
        }
        for (; out[i] != '\0'; i++) {
            if (!isdigit((unsigned char)out[i])) {
                valid = 0;
                break;
            }
            digits++;
        }
        if (valid && digits >= 7 && digits <= 15) {
            return 1;
        }
        puts("Telephone must have 7-15 digits, optionally starting with +.");
    }
    return 0;
}

/* Check YYYY-MM-DD and the real number of days in that month. */
int date_valid(const char *date) {
    static const int days[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    int i, year, month, day, limit;

    if (strlen(date) != 10 || date[4] != '-' || date[7] != '-') {
        return 0;
    }
    for (i = 0; i < 10; i++) {
        if (i != 4 && i != 7 && !isdigit((unsigned char)date[i])) {
            return 0;
        }
    }

    year = (date[0] - '0') * 1000 + (date[1] - '0') * 100;
    year += (date[2] - '0') * 10 + date[3] - '0';
    month = (date[5] - '0') * 10 + date[6] - '0';
    day = (date[8] - '0') * 10 + date[9] - '0';
    if (year < 1 || month < 1 || month > 12) {
        return 0;
    }

    limit = days[month];
    /* February has 29 days in a leap year. */
    if (month == 2) {
        if (year % 400 == 0 || (year % 4 == 0 && year % 100 != 0)) {
            limit = 29;
        }
    }
    return day >= 1 && day <= limit;
}

/* Read a valid calendar date in YYYY-MM-DD form. */
int read_date(const char *prompt, char *out) {
    while (read_text(prompt, out, TEXT_LEN)) {
        if (date_valid(out)) {
            return 1;
        }
        puts("Enter a real calendar date as YYYY-MM-DD.");
    }
    return 0;
}
