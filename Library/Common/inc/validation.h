#ifndef SOE_VALIDATION_H
#define SOE_VALIDATION_H
/* Pure checks. Inputs must point to readable NUL-terminated C strings. */
int name_valid(const char *text);
int phone_valid(const char *text);
int password_valid(const char *text);
int date_valid(const char *date);
#endif
