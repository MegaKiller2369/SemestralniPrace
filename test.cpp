#include "test.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

#define TEST_INPUT_SIZE 512

typedef enum {
    TEST_SINGLE,
    TEST_MULTIPLE,
    TEST_TRUE_FALSE,
    TEST_TEXT,
    TEST_UNKNOWN
} TestQuestionType;

/* Odstrani bile znaky na zacatku a konci retezce. */
static void trimWhitespace(char* text)
{
    char* start = text;

    while (isspace((unsigned char)*start)) {
        start++;
    }

    size_t length = strlen(start);

    while (length > 0 &&
        isspace((unsigned char)start[length - 1])) {
        length--;
    }

    memmove(text, start, length);
    text[length] = '\0';
}

/*
 * Nacte cely radek.
 * Prilis dlouhy vstup zahodi a vyzada novy.
 * Pri konci vstupu nebo chybe vrati false.
 */
static bool readInputLine(char* buffer, int capacity)
{
    for (;;) {
        if (fgets(buffer, capacity, stdin) == NULL) {
            return false;
        }

        char* newline = strchr(buffer, '\n');

        if (newline != NULL) {
            *newline = '\0';
            trimWhitespace(buffer);
            return true;
        }

        int next = getchar();

        if (next == EOF) {
            if (ferror(stdin)) {
                return false;
            }

            trimWhitespace(buffer);
            return true;
        }

        if (next == '\n') {
            trimWhitespace(buffer);
            return true;
        }

        while (next != '\n' && next != EOF) {
            next = getchar();
        }

        if (ferror(stdin)) {
            return false;
        }

        printf("Vstup je prilis dlouhy. Zadej odpoved znovu: ");
        fflush(stdout);
    }
}

static TestQuestionType getQuestionType(const Question* question)
{
    if (compareStringsIgnoreCase(question->type, "SINGLE")) {
        return TEST_SINGLE;
    }

    if (compareStringsIgnoreCase(question->type, "MULTIPLE")) {
        return TEST_MULTIPLE;
    }

    if (compareStringsIgnoreCase(question->type, "TRUE_FALSE")) {
        return TEST_TRUE_FALSE;
    }

    if (compareStringsIgnoreCase(question->type, "TEXT")) {
        return TEST_TEXT;
    }

    return TEST_UNKNOWN;
}

/*
 * Zakladni kontrola dat pred spustenim celeho testu.
 * Detailni kontrola formatu souboru zustava parseru.
 */
static bool isQuestionValid(
    const Question* question,
    TestQuestionType type
)
{
    if (type == TEST_UNKNOWN) {
        return false;
    }

    if (type != TEST_SINGLE && type != TEST_MULTIPLE) {
        return true;
    }

    if (question->numOptions < 1 ||
        question->numOptions > MAX_OPTIONS ||
        question->numAnswers < 1 ||
        question->numAnswers > question->numOptions) {
        return false;
    }

    if (type == TEST_SINGLE && question->numAnswers != 1) {
        return false;
    }

    bool used[MAX_OPTIONS] = { false };

    for (int i = 0; i < question->numAnswers; i++) {
        int answer = question->answer[i];

        if (answer < 1 || answer > question->numOptions) {
            return false;
        }

        if (used[answer - 1]) {
            return false;
        }

        used[answer - 1] = true;
    }

    return true;
}


static bool parseChoices(
    const char* input,
    int optionCount,
    bool allowMultiple,
    bool selected[MAX_OPTIONS]
)
{
    memset(selected, 0, MAX_OPTIONS * sizeof(selected[0]));

    const char* position = input;

    for (;;) {
        while (isspace((unsigned char)*position)) {
            position++;
        }

        if (!isdigit((unsigned char)*position)) {
            return false;
        }

        char* end;
        errno = 0;

        long choice = strtol(position, &end, 10);

        if (errno == ERANGE ||
            choice < 1 ||
            choice > optionCount) {
            return false;
        }

        int index = (int)choice - 1;

        if (selected[index]) {
            return false;
        }

        selected[index] = true;
        position = end;

        while (isspace((unsigned char)*position)) {
            position++;
        }

        if (*position == '\0') {
            return true;
        }

        if (!allowMultiple || *position != ',') {
            return false;
        }

        position++;
    }
}

static bool parseBoolean(const char* input, bool* answer)
{
    if (strcmp(input, "1") == 0 ||
        compareStringsIgnoreCase(input, "true") ||
        compareStringsIgnoreCase(input, "ano")) {
        *answer = true;
        return true;
    }

    if (strcmp(input, "0") == 0 ||
        compareStringsIgnoreCase(input, "false") ||
        compareStringsIgnoreCase(input, "ne")) {
        *answer = false;
        return true;
    }

    return false;
}

static void showQuestion(
    const Question* question,
    TestQuestionType type,
    int number,
    int total
)
{
    printf("\n----------------------------------------\n");
    printf("Otazka %d z %d\n", number, total);
    printf("%s\n", question->text);

    if (type == TEST_SINGLE || type == TEST_MULTIPLE) {
        for (int i = 0; i < question->numOptions; i++) {
            printf("%d) %s\n", i + 1, question->options[i]);
        }
    }

    switch (type) {
    case TEST_SINGLE:
        printf("Zadej cislo jedne moznosti.\n");
        break;

    case TEST_MULTIPLE:
        printf("Zadej vsechny spravne moznosti, napr. 1,3.\n");
        break;

    case TEST_TRUE_FALSE:
        printf("Zadej 1 = pravda, 0 = nepravda.\n");
        break;

    case TEST_TEXT:
        printf("Zadej textovou odpoved.\n");
        break;

    default:
        break;
    }
}


static bool askQuestion(
    const Question* question,
    TestQuestionType type,
    bool* correct
)
{
    char input[TEST_INPUT_SIZE];

    for (;;) {
        printf("Tvoje odpoved: ");
        fflush(stdout);

        if (!readInputLine(input, sizeof(input))) {
            return false;
        }

        if (type == TEST_SINGLE || type == TEST_MULTIPLE) {
            bool selected[MAX_OPTIONS];
            bool expected[MAX_OPTIONS] = { false };

            if (!parseChoices(
                input,
                question->numOptions,
                type == TEST_MULTIPLE,
                selected)) {
                printf("Neplatna volba. Pouzij cisla nabizenych "
                    "moznosti bez opakovani.\n");
                continue;
            }

            for (int i = 0; i < question->numAnswers; i++) {
                expected[question->answer[i] - 1] = true;
            }

            *correct = true;

            for (int i = 0; i < question->numOptions; i++) {
                if (selected[i] != expected[i]) {
                    *correct = false;
                    break;
                }
            }

            return true;
        }

        if (type == TEST_TRUE_FALSE) {
            bool answer;

            if (!parseBoolean(input, &answer)) {
                printf("Neplatny vstup. Pouzij 1/0, true/false "
                    "nebo ano/ne.\n");
                continue;
            }

            *correct = (answer == question->boolAnswer);
            return true;
        }

        if (type == TEST_TEXT) {
            if (input[0] == '\0') {
                printf("Odpoved nesmi byt prazdna.\n");
                continue;
            }

            char expected[QUESTION_TEXT_SIZE];

            strcpy(expected, question->textAnswer);
            trimWhitespace(expected);

            *correct = compareStringsIgnoreCase(input, expected);
            return true;
        }

        return false;
    }
}

static void showResult(const TestResult* result)
{
    printf("\n========================================\n");

    if (result->completed) {
        double percentage =
            100.0 * result->correctAnswers / result->totalQuestions;

        printf("Test dokoncen.\n");
        printf("Spravne odpovedi: %d z %d\n",
            result->correctAnswers,
            result->totalQuestions);
        printf("Chybne odpovedi: %d\n",
            result->answeredQuestions - result->correctAnswers);
        printf("Uspesnost: %.1f %%\n", percentage);
    }
    else {
        printf("Test byl prerusen. Vysledek neni konecny.\n");
        printf("Zodpovezeno: %d z %d\n",
            result->answeredQuestions,
            result->totalQuestions);
        printf("Z toho spravne: %d\n", result->correctAnswers);
    }

    printf("========================================\n");
}

TestResult runTest(const Question* testQuestions, int count)
{
    TestResult result = { 0, 0, 0, false };

    if (testQuestions == NULL || count <= 0) {
        fprintf(stderr, "Test nelze spustit: zadne otazky.\n");
        return result;
    }

    for (int i = 0; i < count; i++) {
        TestQuestionType type = getQuestionType(&testQuestions[i]);

        if (!isQuestionValid(&testQuestions[i], type)) {
            fprintf(stderr,
                "Test nelze spustit: neplatna otazka %d.\n",
                i + 1);
            return result;
        }
    }

    result.totalQuestions = count;

    printf("\nZacina test. Pocet otazek: %d\n", count);

    for (int i = 0; i < count; i++) {
        const Question* question = &testQuestions[i];
        TestQuestionType type = getQuestionType(question);
        bool correct = false;

        showQuestion(question, type, i + 1, count);

        if (!askQuestion(question, type, &correct)) {
            showResult(&result);
            return result;
        }

        result.answeredQuestions++;

        if (correct) {
            result.correctAnswers++;
            printf("Spravne!\n");
        }
        else {
            printf("Spatne.\n");
        }
    }

    result.completed = true;
    showResult(&result);

    return result;
}