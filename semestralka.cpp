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

#define TEST_DIRECTORY "C:\\Users\\matej\\OneDrive\\Desktop\\prace\\SemestralniPrace\\"
#define REQUIRED_QUESTION_COUNT 5
#define MENU_INPUT_SIZE 128
#define STATS_MENU_OPTION 5

char jmeno[50] = "";
char pohlavi[50] = "";
int test = 0;
int vek = 0;

typedef struct TestInfo {
    const char* name;
    const char* fileBasename;
} TestInfo;

typedef struct ScoreRecord {
    char name[50];
    int age;
    char gender[50];
    char testName[64];
    int correctAnswers;
    int totalQuestions;
    double successRate;
} ScoreRecord;

static const TestInfo availableTests[] = {
    { "Mesta",    "test1.txt" },
    { "Jidlo",    "test2.txt" },
    { "Zdravi",   "test3.txt" },
    { "Pocitace", "test4.txt" }
};

static const char* const fallbackDirectories[] = {
    "",
    TEST_DIRECTORY,
    "C:\\Users\\matej\\source\\repos\\semestralka\\",
    "..\\..\\..\\",
    "..\\..\\..\\..\\"
};

#define TEST_COUNT \
    ((int)(sizeof(availableTests) / sizeof(availableTests[0])))

#define FALLBACK_DIR_COUNT \
    ((int)(sizeof(fallbackDirectories) / sizeof(fallbackDirectories[0])))

static ScoreRecord* scoreboard = NULL;
static int scoreboardCount = 0;

static void clearQuestions(void)
{
    free(questions);
    questions = NULL;
    questionCount = 0;
}

static void clearScoreboard(void)
{
    free(scoreboard);
    scoreboard = NULL;
    scoreboardCount = 0;
}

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

    printf("%d - Zobrazit vsechny statistiky\n", STATS_MENU_OPTION);
    printf("0 - Ukoncit program\n");
    printf("----------------------------------------\n");
}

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

        if (input[1] != '\0' || !isdigit((unsigned char)input[0])) {
            printf("Zadej jedno cislo: 0 az %d nebo %d.\n",
                TEST_COUNT, STATS_MENU_OPTION);
            continue;
        }

        int choice = input[0] - '0';
        bool isValid = (choice == 0) ||
            (choice >= 1 && choice <= TEST_COUNT) ||
            (choice == STATS_MENU_OPTION);

        if (!isValid) {
            printf("Zadej jedno cislo: 0 az %d nebo %d.\n",
                TEST_COUNT, STATS_MENU_OPTION);
            continue;
        }

        return choice;
    }
}

static bool recordScore(const char* testName, const TestResult* result)
{
    if (result == NULL || !result->completed || result->totalQuestions <= 0) {
        return false;
    }

    ScoreRecord* grown = (ScoreRecord*)realloc(
        scoreboard, (size_t)(scoreboardCount + 1) * sizeof(ScoreRecord));

    if (grown == NULL) {
        fprintf(stderr, "Nepodarilo se ulozit vysledek do statistik.\n");
        return false;
    }

    scoreboard = grown;

    ScoreRecord* entry = &scoreboard[scoreboardCount];
    memset(entry, 0, sizeof(*entry));
    snprintf(entry->name, sizeof(entry->name), "%s", jmeno);
    entry->age = vek;
    snprintf(entry->gender, sizeof(entry->gender), "%s", pohlavi);
    snprintf(entry->testName, sizeof(entry->testName), "%s", testName);
    entry->correctAnswers = result->correctAnswers;
    entry->totalQuestions = result->totalQuestions;
    entry->successRate =
        100.0 * (double)result->correctAnswers / (double)result->totalQuestions;

    scoreboardCount++;
    return true;
}

static int compareScoreRecords(const void* a, const void* b)
{
    const ScoreRecord* recA = (const ScoreRecord*)a;
    const ScoreRecord* recB = (const ScoreRecord*)b;

    if (recA->successRate > recB->successRate) {
        return -1;
    }

    if (recA->successRate < recB->successRate) {
        return 1;
    }

    if (recA->correctAnswers > recB->correctAnswers) {
        return -1;
    }

    if (recA->correctAnswers < recB->correctAnswers) {
        return 1;
    }

    return strcmp(recA->name, recB->name);
}

static void showStatistics(void)
{
    printf("\n========================================\n");
    printf("        VSECHNY STATISTIKY (SCOREBOARD)\n");
    printf("========================================\n");

    if (scoreboardCount <= 0 || scoreboard == NULL) {
        printf("Zatim nejsou ulozene zadne vysledky.\n");
        printf("========================================\n");
        return;
    }

    qsort(scoreboard, (size_t)scoreboardCount, sizeof(ScoreRecord),
        compareScoreRecords);

    for (int i = 0; i < scoreboardCount; i++) {
        const ScoreRecord* rec = &scoreboard[i];
        printf("%d. %s | Vek: %d | Pohlavi: %s | Test: %s | "
            "Skore: %d/%d (%.1f %%)\n",
            i + 1,
            rec->name,
            rec->age,
            rec->gender,
            rec->testName,
            rec->correctAnswers,
            rec->totalQuestions,
            rec->successRate);
    }

    printf("========================================\n");
}

static FILE* openTestFile(const char* fileBasename, char* resolvedPath, size_t pathSize)
{
    for (int i = 0; i < FALLBACK_DIR_COUNT; i++) {
        int written = snprintf(resolvedPath, pathSize, "%s%s",
            fallbackDirectories[i], fileBasename);

        if (written < 0 || (size_t)written >= pathSize) {
            continue;
        }

        FILE* candidate = fopen(resolvedPath, "r");
        if (candidate != NULL) {
            return candidate;
        }
    }

    snprintf(resolvedPath, pathSize, "%s%s", TEST_DIRECTORY, fileBasename);
    return fopen(resolvedPath, "r");
}

static bool loadSelectedTest(const TestInfo* selectedTest)
{
    clearQuestions();

    char resolvedPath[512];
    FILE* file = openTestFile(selectedTest->fileBasename,
        resolvedPath, sizeof(resolvedPath));

    if (file == NULL) {
        fprintf(stderr, "Nelze otevrit soubor: %s\n", resolvedPath);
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
        clearScoreboard();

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
            clearScoreboard();

            if (ferror(stdin)) {
                fprintf(stderr, "\nChyba pri cteni vstupu.\n");
                return EXIT_FAILURE;
            }

            printf("\nKonec vstupu. Program se ukoncuje.\n");
            return EXIT_SUCCESS;
        }

        if (test == 0) {
            clearScoreboard();
            printf("Program ukoncen.\n");
            return EXIT_SUCCESS;
        }

        if (test == STATS_MENU_OPTION) {
            showStatistics();
            continue;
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
            clearScoreboard();
            fprintf(stderr, "Test nebyl dokoncen.\n");
            return EXIT_FAILURE;
        }

        recordScore(selectedTest->name, &result);

        printf("\nVracis se do nabidky testu.\n");
    }
}