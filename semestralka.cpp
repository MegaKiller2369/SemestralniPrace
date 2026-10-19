// semestralka.cpp: Definuje vstupní bod pro aplikaci.
//
#include <stdbool.h>
#include "semestralka.h"

using namespace std;

char jmeno[50] = "";
int vek = 0;

int main() {
	printf("Zadejte jmeno: ");
	scanf_s("%s", jmeno, sizeof(jmeno));



	printf("Zadejte vek: ");
	scanf_s("%d", &vek);
	printf("\n");


	return 0;
}
