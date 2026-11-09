#include "questionparser.h"
#include "utils.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

Question* questions = NULL;
int questionCount = 0;

// Compare a field label or marker while leaving its following value untouched.
static bool startsWithIgnoreCase(const char* text, const char* prefix) {
    size_t length = strlen(prefix);
    char start[16];
    if (length >= sizeof(start) || strlen(text) < length) {
        return false;
    }
    memcpy(start, text, length);
    start[length] = '\0';
    return compareStringsIgnoreCase(start, prefix);
}

static bool parseAnswer(Question* question, const char* value) {
    while (isspace((unsigned char)*value)) {
        value++;
    }
    // if the question type is TEXT, store the answer in textAnswer and return true
    if (compareStringsIgnoreCase(question->type, "TEXT")) {
        size_t length = strcspn(value, "\r\n");
        // OPRAVA: Fix limitu na tvrdých 256, aby nepadalo kvůli sizeof ukazatele
        if (length == 0 || length >= 256) {
            return false;
        }
        memcpy(question->textAnswer, value, length);
        question->textAnswer[length] = '\0';
        question->numAnswers = 1;
        return true;
    }

    if (compareStringsIgnoreCase(question->type, "TRUE_FALSE")) {
        char token[6];
        // OPRAVA: Odstraněno chybové %n, protože se v některých kompilátorech neaktualizuje
        if (sscanf(value, "%5s", token) != 1) {
            return false;
        }
        bool answer;
        if (compareStringsIgnoreCase(token, "TRUE")) {
            answer = true;
        }
        else if (compareStringsIgnoreCase(token, "FALSE")) {
            answer = false;
        }
        else {
            return false;
        }

        // OPRAVA: Bezpečnější manuální validace, že za slovem TRUE/FALSE nenásleduje další text
        const char* p = value + strlen(token);
        while (isspace((unsigned char)*p)) p++;
        if (*p != '\0') return false;

        question->boolAnswer = answer;
        question->numAnswers = 1;
        return true;
    }

    bool multiple = compareStringsIgnoreCase(question->type, "MULTIPLE");
    if (!multiple && !compareStringsIgnoreCase(question->type, "SINGLE")) {
        return false;
    }

    int answers[10];
    int numAnswers = 0;
    do {
        char* end;
        errno = 0;
        long answer = strtol(value, &end, 10);
        if (end == value || errno == ERANGE || answer < 1 || answer > INT_MAX || answer > question->numOptions || numAnswers >= 10) {
            return false;
        }
        answers[numAnswers++] = (int)answer;
        while (isspace((unsigned char)*end)) {
            end++;
        }
        if (*end == '\0') {
            memcpy(question->answer, answers, numAnswers * sizeof(answers[0]));
            question->numAnswers = numAnswers;
            return true;
        }
        if (!multiple || *end != ',') {
            return false;
        }
        value = end + 1;
    } while (true);
}

static void getParseQuestion(char** text, int count) {
    Question* tmp_questions = (Question*)realloc(questions, (questionCount + 1) * sizeof(Question));
    if (tmp_questions == NULL) {
        fprintf(stderr, "Memory allocation failed while parsing question %d\n", questionCount + 1);
        exit(EXIT_FAILURE);
    }
    questions = tmp_questions;

    Question* question = &questions[questionCount];
    memset(question, 0, sizeof(*question)); // Initialize all fields to zero
    questionCount++;

    // Read the type first, independently of the order of the other fields.
    int numTypes = 0;
    for (int i = 0; i < count; i++) {
        if (startsWithIgnoreCase(text[i], "TYPE:")) {
            numTypes++;
            sscanf(text[i] + 5, " %19s", question->type);
        }
    }
    if (numTypes != 1 || (!compareStringsIgnoreCase(question->type, "SINGLE") && !compareStringsIgnoreCase(question->type, "MULTIPLE") &&
        !compareStringsIgnoreCase(question->type, "TEXT") && !compareStringsIgnoreCase(question->type, "TRUE_FALSE"))) {
        fprintf(stderr, "Missing, repeated, or invalid type in question %d\n", questionCount);
        exit(EXIT_FAILURE);
    }

    const char* answerValue = NULL;
    for (int i = 0; i < count; i++) {
        const char* line = text[i];
        if (startsWithIgnoreCase(line, "TEXT:")) {
            sscanf(line + 5, " %255[^\r\n]", question->text);
        }
        else if (startsWithIgnoreCase(line, "OPTION:")) {
            if (question->numOptions >= 10) {
                fprintf(stderr, "Too many options in question %d\n", questionCount);
                exit(EXIT_FAILURE);
            }
            if (sscanf(line + 7, " %255[^\r\n]", question->options[question->numOptions]) == 1) {
                question->numOptions++;
            }
        }
        else if (startsWithIgnoreCase(line, "ANSWER:")) {
            if (answerValue != NULL) {
                fprintf(stderr, "Repeated ANSWER in question %d\n", questionCount);
                exit(EXIT_FAILURE);
            }
            answerValue = line + 7;
        }
    }
    // Validate numeric answers only after all options have been collected.
    if (answerValue == NULL || !parseAnswer(question, answerValue)) {
        fprintf(stderr, "Missing or invalid %s answer in question %d\n", question->type, questionCount);
        exit(EXIT_FAILURE);
    }
}

void parseQuestions(FILE* file) {
    char line[256]; // Buffer to read each line from the file
    bool inQuestionBlock = false;

    char** tmp = NULL; // Temporary storage for lines in the current question block
    int count = 0;     // Count of lines in the current question block

    for (; fgets(line, sizeof(line), file);) {
        if (line[0] != '\n' && line[0] != '\r') { // Skips empty lines on both Linux and Windows

            if (startsWithIgnoreCase(line, "[QUESTION]")) {
                inQuestionBlock = true;
            }
            else if (startsWithIgnoreCase(line, "[END]")) {
                inQuestionBlock = false;
                getParseQuestion(tmp, count);
                for (int i = 0; i < count; i++) {
                    free(tmp[i]);
                }
                free(tmp);
                tmp = NULL;
                count = 0;
            }
            else if (inQuestionBlock) {
                char** temp = (char**)realloc(tmp, (count + 1) * sizeof(char*));
                if (temp == NULL) {
                    exit(EXIT_FAILURE);
                }
                tmp = temp;

                tmp[count] = strdup(line);
                count++;
            }
        }
    }

    for (int i = 0; i < count; i++) {
        free(tmp[i]);
    }
    free(tmp);
}