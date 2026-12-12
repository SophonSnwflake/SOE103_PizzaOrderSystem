#ifndef SOE_UTILS_H
#define SOE_UTILS_H

#include "pizza_config.h"

/* Input_GetCommand reports this state; Input_ClearBack clears only INPUT_BACK. */
#define INPUT_NORMAL 0
#define INPUT_BACK 1
#define INPUT_EXIT 2

/* Text readers return 1 for valid input, or 0 for cancellation/end of input. */
int Input_ReadText(const char *prompt, char *out, int capacity);
int Input_ReadName(const char *prompt, char *out);
int Input_ReadPhone(const char *prompt, char *out);
int Input_ReadDate(const char *prompt, char *out);

/* Numeric readers return -1 when cancelled or when input ends. */
int Input_ReadInt(const char *prompt, int low, int high);
int Input_ReadMoney(const char *prompt, int minimum);

int Input_GetCommand(void);
void Input_ClearBack(void);

/* Output_PrintMoney displays cents with exactly two decimal places. */
void Output_PrintMoney(int cents);

#endif
