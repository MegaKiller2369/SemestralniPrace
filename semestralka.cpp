// semestralka.cpp: Definuje vstupní bod pro aplikaci.
//
#include <stdio.h>
#include <stdbool.h>
#include "semestralka.h"

using namespace std;

char jmeno[50] = "";
char pohlavi[50] = "";
int test = 0;

int vek = 0;

int main() {
	printf("Zadejte jmeno: ");
	scanf_s("%s", jmeno, sizeof(jmeno));
	printf("\n");

	printf("Zadejte vek: ");
	scanf_s("%d", &vek);
	printf("\n");

	printf("Zadejte pohlavi: ");
	scanf_s("%s", pohlavi, sizeof(pohlavi));
	printf("\n");

    printf("\nVyber si test:\n");
    printf("1 - Test 1\n");
    printf("2 - Test 2\n");
    printf("3 - Test na rasismus\n");
    printf("4 - Politicky test\n");
    printf("5 - Test 5\n");
    printf("Zadejte cislo testu: ");


    if (scanf("%d", &test) != 1) {
        printf("Neplatny vstup. Musis zadat cislo.\n");
        return 1;
    }

    switch (test) {
      case 1:
          printf("Vybral sis Test 1.\n");
          break;

      case 2:
          printf("Vybral sis Test 2.\n");
          break;

      case 3:
          printf("Vybral sis test na rasismus.\n");
          break;

      case 4:
          printf("Vybral sis politicky test.\n");
          break;

      case 5:
          printf("Vybral sis Test 5.\n");
          break;

      default:
          printf("Neplatna volba. Vyber cislo od 1 do 5.\n");
          break;
    }
 

	return 0;
}
