#include "./strtod.h"
#include <stdint.h>
#include <stdio.h>

// Returns 1 if it's allowed or 0 if it's not
static int check_allowed(const char *c) {
  switch (*c) {
  case '0':
  case '1':
  case '2':
  case '3':
  case '4':
  case '5':
  case '6':
  case '7':
  case '8':
  case '9':
  case '.':
    return 1;
  default:
    return 0;
  }
}

// Returns 0 or above if no error happened, and returns -1 for errors.
double string_to_number(char *string) {
  char *current_char = string;
  double result = 0;
  uint64_t decimal_divider = 1;
  uint64_t int_result = 0;
  int dot_used = 0;

  while (*current_char != '\0') {
    if (check_allowed(current_char) == 0) {
      printf("Cannot convert character '%c' into a number!\n", *current_char);
      return -1;
    }

    if (*current_char == '.') {
      if (dot_used == 0) {
        dot_used = 1;
        current_char++;
        continue;
      } else {
        printf("Cannot have 2 dots in the same number!\n");
        return -1;
      }
    }

    int digit = *current_char - '0';
    if (int_result <= (UINT64_MAX - digit) / 10) {
      int_result = 10 * int_result + digit;
      if (dot_used == 1)
        decimal_divider *= 10;
    } else
      break;

    current_char++;
  }

  result = (double)int_result;
  result /= decimal_divider;

  return result;
}
