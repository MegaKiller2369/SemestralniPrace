// semestralka.cpp: Definuje vstupní bod pro aplikaci.
//
#include <stdio.h>
#include <stdbool.h>
#include "semestralka.h"

using namespace std;

char jmeno[50] = "";
int vek = 0;

int main() {
	printf("Zadejte jmeno: \n");
	scanf("%s", jmeno, sizeof(jmeno));



	printf("Zadejte vek: ");
	scanf("%d", &vek);
	printf("\n");


	return 0;
}
