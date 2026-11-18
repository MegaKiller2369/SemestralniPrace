#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <limits.h>

#include "semestralka.h"
#include "questionparser.h"
#include "test.h"

#define TEST_DIRECTORY "C:\\Users\\matej\\source\\repos\\semestralka\\"
#define REQUIRED_QUESTION_COUNT 5
#define MENU_INPUT_SIZE 128

char jmeno[50] = "";
char pohlavi[50] = "";
int test = 0;
int vek = 0;

typedef struct TestInfo {
    const char* name;
    const char* filename;
} TestInfo;

static const TestInfo availableTests[] = {
    { "Mesta",    TEST_DIRECTORY "test1.txt" },
    { "Jidlo",    TEST_DIRECTORY "test2.txt" },
    { "Zdravi",   TEST_DIRECTORY "test3.txt" },
    { "Pocitace", TEST_DIRECTORY "test4.txt" }
};

#define TEST_COUNT \
    ((int)(sizeof(availableTests) / sizeof(availableTests[0])))

static void clearQuestions(void)
{
    free(questions);
    questions = NULL;
    questionCount = 0;
}

/*
 * Nacte jeden radek. Prilis dlouhy radek zahodi a vrati 1.
 * Vraci: 0 = OK, 1 = prilis dlouhy, -1 = konec vstupu/chyba.
 */
static int readLine(char* buffer, int capacity)
{
    if (fgets(buffer, capacity, stdin) == NULL) {
        return -1;
    }

    char* newline = strchr(buffer, '\n');

    if (newline != NULL) {
        *newline = '\0';
        return 0;
    }

    int next = getchar();

    if (next == '\n' || next == EOF) {
        return ferror(stdin) ? -1 : 0;
    }

    while (next != '\n' && next != EOF) {
        next = getchar();
    }

    return ferror(stdin) ? -1 : 1;
}

static void trim(char* text)
{
    char* start = text;

    while (isspace((unsigned char)*start)) {
        start++;
    }

    size_t length = strlen(start);

    while (length > 0 && isspace((unsigned char)start[length - 1])) {
        length--;
    }

    memmove(text, start, length);
    text[length] = '\0';
}

/* Nacte neprazdny text. Vraci false pri konci vstupu nebo chybe. */
static bool readUserText(const char* prompt, char* destination, int capacity)
{
    for (;;) {
        printf("%s", prompt);
        fflush(stdout);

        int status = readLine(destination, capacity);

        if (status < 0) {
            return false;
        }

        if (status > 0) {
            printf("Vstup je prilis dlouhy. Maximum je %d znaku.\n",
                capacity - 1);
            continue;
        }

        trim(destination);

        if (destination[0] == '\0') {
            printf("Tento udaj nesmi byt prazdny.\n");
            continue;
        }

        return true;
    }
}

bool prihlaseniUzivatele(void)
{
    char ageInput[32];

    printf("\n========================================\n");
    printf("             UDAJE UZIVATELE\n");
    printf("========================================\n");

    if (!readUserText("Zadej jmeno a prijmeni: ",
        jmeno, (int)sizeof(jmeno))) {
        return false;
    }

    for (;;) {
        if (!readUserText("Zadej vek: ",
            ageInput, (int)sizeof(ageInput))) {
            return false;
        }

        char* end;
        errno = 0;
        long enteredAge = strtol(ageInput, &end, 10);

        if (end == ageInput || *end != '\0' || errno == ERANGE ||
            enteredAge < 1 || enteredAge > 120) {
            printf("Zadej cele cislo od 1 do 120.\n");
            continue;
        }

        vek = (int)enteredAge;
        break;
    }

    if (!readUserText("Zadej pohlavi (napr. muz, zena, jine, neuvedeno): ",
        pohlavi, (int)sizeof(pohlavi))) {
        return false;
    }

    printf("\nZadane udaje:\n");
    printf("Jmeno: %s\n", jmeno);
    printf("Vek: %d\n", vek);
    printf("Pohlavi: %s\n", pohlavi);

    return true;
}

static void showMenu(void)
{
    printf("\n========================================\n");
    printf("             VYBER TESTU\n");
    printf("========================================\n");

    for (int i = 0; i < TEST_COUNT; i++) {
        printf("%d - %s\n", i + 1, availableTests[i].name);
    }

    printf("0 - Ukoncit program\n");
    printf("----------------------------------------\n");
}

/* Vraci 0 az TEST_COUNT, nebo -1 pri konci vstupu/chybe. */
static int readMenuChoice(void)
{
    char input[MENU_INPUT_SIZE];

    for (;;) {
        printf("Tvoje volba: ");
        fflush(stdout);

        int status = readLine(input, (int)sizeof(input));

        if (status < 0) {
            return -1;
        }

        if (status > 0) {
            printf("Vstup je prilis dlouhy.\n");
            continue;
        }

        trim(input);

        if (input[0] < '0' || input[0] > '0' + TEST_COUNT ||
            input[1] != '\0') {
            printf("Zadej jedno cislo od 0 do %d.\n", TEST_COUNT);
            continue;
        }

        return input[0] - '0';
    }
}

static bool loadSelectedTest(const TestInfo* selectedTest)
{
    clearQuestions();

    FILE* file = fopen(selectedTest->filename, "r");

    if (file == NULL) {
        fprintf(stderr, "Nelze otevrit soubor: %s\n",
            selectedTest->filename);
        perror("Duvod");
        return false;
    }

    bool parsed = parseQuestions(file);

    if (fclose(file) != 0) {
        perror("Nepodarilo se zavrit soubor s testem");
        clearQuestions();
        return false;
    }

    if (!parsed) {
        fprintf(stderr,
            "Soubor testu obsahuje chybu. Test se nespusti.\n");
        clearQuestions();
        return false;
    }

    if (questionCount != REQUIRED_QUESTION_COUNT) {
        fprintf(stderr,
            "Test musi obsahovat presne %d otazek, "
            "ale bylo nacteno %d.\n",
            REQUIRED_QUESTION_COUNT, questionCount);
        clearQuestions();
        return false;
    }

    return true;
}

int main(void)
{
    if (!prihlaseniUzivatele()) {
        if (ferror(stdin)) {
            fprintf(stderr, "\nChyba pri nacitani udaju uzivatele.\n");
            return EXIT_FAILURE;
        }

        printf("\nZadavani udaju bylo ukonceno.\n");
        return EXIT_SUCCESS;
    }

    for (;;) {
        showMenu();

        test = readMenuChoice();

        if (test == -1) {
            if (ferror(stdin)) {
                fprintf(stderr, "\nChyba pri cteni vstupu.\n");
                return EXIT_FAILURE;
            }

            printf("\nKonec vstupu. Program se ukoncuje.\n");
            return EXIT_SUCCESS;
        }

        if (test == 0) {
            printf("Program ukoncen.\n");
            return EXIT_SUCCESS;
        }

        const TestInfo* selectedTest = &availableTests[test - 1];

        if (!loadSelectedTest(selectedTest)) {
            printf("Vyber jiny test nebo oprav soubor.\n");
            continue;
        }

        printf("\nVybrany test: %s\n", selectedTest->name);

        TestResult result = runTest(questions, questionCount);

        clearQuestions();

        if (!result.completed) {
            fprintf(stderr, "Test nebyl dokoncen.\n");
            return EXIT_FAILURE;
        }

        printf("\nVracis se do nabidky testu.\n");
    }
}