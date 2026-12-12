#include "validation.h"
#include "pizza_config.h"
#include <ctype.h>
#include <string.h>

int Validation_IsPasswordValid(const char *text)
{
    if (text == NULL) {
        return 0;
    }
    if (text[0] == '\0') {
        return 0;
    }
    if (strlen(text) >= TEXT_LEN) {
        return 0;
    }
    return 1;
}

int Validation_IsNameValid(const char *text)
{
    size_t firstNonSpace;
    if (!Validation_IsPasswordValid(text)) {
        return 0;
    }
    /* strspn counts the leading characters from this whitespace set. */
    firstNonSpace = strspn(text, " \t\r\n\v\f");
    if (text[firstNonSpace] == '\0') {
        return 0;
    }
    return 1;
}

int Validation_IsPhoneValid(const char *text)
{
    int i = 0;
    int digits = 0;
    if (!Validation_IsPasswordValid(text)) {
        return 0;
    }
    if (text[0] == '+') {
        i = 1;
    }
    while (text[i] != '\0') {
        if (text[i] < '0' || text[i] > '9') {
            return 0;
        }
        digits++;
        i++;
    }
    if (digits < 7 || digits > 15) {
        return 0;
    }
    return 1;
}

int Validation_IsDateValid(const char *date)
{
    static const int days[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int i;
    int year;
    int month;
    int day;
    int limit;

    if (date == NULL) {
        return 0;
    }
    if (strlen(date) != 10) {
        return 0;
    }
    if (date[4] != '-' || date[7] != '-') {
        return 0;
    }
    for (i = 0; i < 10; i++) {
        if (i == 4 || i == 7) {
            continue;
        }
        if (!isdigit((unsigned char)date[i])) {
            return 0;
        }
    }

    year = (date[0] - '0') * 1000 + (date[1] - '0') * 100;
    year += (date[2] - '0') * 10 + date[3] - '0';
    month = (date[5] - '0') * 10 + date[6] - '0';
    day = (date[8] - '0') * 10 + date[9] - '0';
    if (year < 1) {
        return 0;
    }
    if (month < 1 || month > 12) {
        return 0;
    }

    limit = days[month];
    if (month == 2) {
        /* Century years need the 400-year rule, not just the 4-year rule. */
        if (year % 400 == 0) {
            limit = 29;
        } else if (year % 100 == 0) {
            limit = 28;
        } else if (year % 4 == 0) {
            limit = 29;
        }
    }
    if (day < 1 || day > limit) {
        return 0;
    }
    return 1;
}
