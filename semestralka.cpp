#include "semestralka.h"
#include "questionparser.h"
#include <stdbool.h>
#include <stdio.h>

// OPRAVA: Změněna cesta k souboru. 
// Pokud by to stále padalo, zkus sem zadat absolutní cestu (např. "C:/MojeSlozka/test1.txt")
#define filename "C:\\Users\\matej\\source\\repos\\semestralka\\test1.txt"

char jmeno[50] = "";
char pohlavi[50] = "";
int test = 0;
int vek = 0;

FILE* testFile = NULL;

int main() {
    testFile = fopen(filename, "r");
    if (testFile == NULL) {
        // OPRAVA: Přidáno \n na konec výpisu, jinak to konzole spolkne
        printf("The file is not opened.\n");
        return 1;
    }

    parseQuestions(testFile);
    // OPRAVA: Přidáno \n
    printf("Questions were parsed successfully!\n");

    if (fclose(testFile) != 0) {
        perror("Error closing file");
        return 1;
    }

    /**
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
      */

    return 0;
}

void prihlaseniUzivatele(void) {
    printf("Zadejte jmeno: \n");
    scanf("%49s", jmeno);

    printf("Zadejte vek: ");
    scanf("%d", &vek);
    printf("\n");

    printf("Zadejte pohlavi: ");
    scanf("%49s", pohlavi);
    printf("\n");
}