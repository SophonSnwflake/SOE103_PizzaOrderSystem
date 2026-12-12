#ifndef SOE_VALIDATION_H
#define SOE_VALIDATION_H

/* Return 1 for valid data and 0 otherwise, including NULL.
   Non-NULL inputs must point to readable NUL-terminated C strings. */
int Validation_IsNameValid(const char *text);
int Validation_IsPhoneValid(const char *text);
int Validation_IsPasswordValid(const char *text);
int Validation_IsDateValid(const char *date);

#endif
