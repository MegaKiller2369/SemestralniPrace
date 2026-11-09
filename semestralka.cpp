#include "semestralka.h"
#include "questionparser.h"
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#define filename "./test1.txt"

char jmeno[50] = "";
char pohlavi[50] = "";
int test = 0;
int vek = 0;

int main(void) {
  FILE *testFile = fopen(filename, "r");
  if (testFile == NULL) {
    printf("The file is not opened.\n");
    return 1;
  }

  bool parsed = parseQuestions(testFile);
  if (parsed) {
    printf("Questions were parsed successfully!\n");
  } else {
    fprintf(stderr, "Questions could not all be parsed successfully.\n");
  }

  free(questions);
  questions = NULL;
  questionCount = 0;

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

  return parsed ? 0 : 1;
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
