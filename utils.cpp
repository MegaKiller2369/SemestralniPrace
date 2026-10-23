#include "utils.h"
#include <cstdlib>
#include <ctype.h>
#include <stdio.h>

void to_lowercase(char *str) {
  for (int i = 0; str[i] != '\0'; i++) {
    str[i] = tolower((unsigned char)str[i]);
  }
}
// compare strings no matter the case
bool compareStringsIgnoreCase(const char *str1, const char *str2) {
  if (str1 == NULL || str2 == NULL) {
    return false;
  }

  while (*str1 != '\0' && *str2 != '\0') {
    if (tolower((unsigned char)*str1) != tolower((unsigned char)*str2)) {
      return false;
    }
    str1++;
    str2++;
  }
  return *str1 == '\0' && *str2 == '\0'; // if both strings reached the end, they are equal
}

void parseIntList(const char *str, int *outArray) {
  int *outTmp = outArray;
  while (*str != '\0') {
    while (isspace((unsigned char)*str)) {
      str++;
    }
    if (isdigit(*str)) {
      int *tmp = (int *)realloc(outTmp, sizeof(int) * (outTmp - outArray + 1));
      if (tmp == NULL) {
        return;
      }
      outTmp = tmp;
      sscanf(str, "%d", outTmp);
      str++;
    }
    while (*str != '\0') {
      str++;
    }
  }
}
