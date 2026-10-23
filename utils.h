#ifndef UTILS_H
#define UTILS_H

#include <stdbool.h>
#include <stdio.h>

void to_lowercase(char *str);
bool compareStringsIgnoreCase(const char *str1, const char *str2);
void parseIntList(const char *str, int *outArray);

#endif
