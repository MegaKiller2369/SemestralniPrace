#include "utils.h"
#include <ctype.h>
#include <string.h>

bool compareStringsIgnoreCase(const char* str1, const char* str2) {
    if (str1 == NULL || str2 == NULL) {
        return false;
    }

    char first[2] = { 0 };
    char second[2] = { 0 };
    do {
        first[0] = (char)tolower((unsigned char)*str1);
        second[0] = (char)tolower((unsigned char)*str2);
        if (strcmp(first, second) != 0) return false;
        if (*str1 == '\0') return true;
        str1++;
        str2++;
    } while (true);
}