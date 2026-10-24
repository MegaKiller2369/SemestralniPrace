#ifndef SEMESTRALKA_H
#define SEMESTRALKA_H

#include "questionparser.h"
#include <stdbool.h>
#include <stdio.h>

extern char jmeno[50];
extern char pohlavi[50];
extern int test;
extern int vek;

extern FILE *testFile;

int main();
void prihlaseniUzivatele(void);

#endif
