#include "validation.h"
#include "pizza_config.h"
#include <ctype.h>
#include <string.h>

int password_valid(const char *text) {
    return text && text[0] && strlen(text) < TEXT_LEN;
}
int name_valid(const char *text) {
    return password_valid(text) && text[strspn(text, " \t\r\n\v\f")] != '\0';
}
int phone_valid(const char *text) {
    int i, digits = 0;
    if (!password_valid(text)) return 0;
    i = text[0] == '+' ? 1 : 0;
    for (; text[i]; ++i) {
        if (text[i] < '0' || text[i] > '9') return 0;
        ++digits;
    }
    return digits >= 7 && digits <= 15;
}

int date_valid(const char *date) {
    static const int days[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    int i, year, month, day, limit;

    if (!date || strlen(date) != 10 || date[4] != '-' || date[7] != '-') {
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
