#include "utils.h"
#include <cstdlib>
#include <ctype.h>
#include <stdio.h>

void to_lowercase(char* str) {
    for (int i = 0; str[i] != '\0'; i++) {
        str[i] = tolower((unsigned char)str[i]);
    }
}

// compare strings no matter the case
bool compareStringsIgnoreCase(const char* str1, const char* str2) {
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

void parseIntList(const char* str, int* outArray) {
    if (str == NULL || outArray == NULL) return;

    int count = 0;
    const char* p = str;
    char* end;

    while (*p != '\0') {
        // Přeskočíme mezery a případné oddělovače (např. čárky)
        while (isspace((unsigned char)*p) || *p == ',') {
            p++;
        }

        if (*p == '\0') break;

        // strtol načte číslo a pointer 'end' nastaví za konec toho čísla
        long val = strtol(p, &end, 10);

        if (p != end) { // Pokud se úspěšně přečetlo číslo
            outArray[count] = (int)val;
            count++;
            p = end; // Posunu se přesně za načtené číslo
        }
        else {
            // Pokud tam je nějaký neplatný znak, posunü se o 1, abych nezůstal v nekonečn´ým cyklu
            p++;
        }
    }
}