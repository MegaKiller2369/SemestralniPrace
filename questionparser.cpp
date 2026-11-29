#include "questionparser.h"
#include "utils.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#define LINE_FEED '\n'
#define LINE_ENDING_CHARS "\r\n"

typedef enum { SINGLE, MULTIPLE, TRUE_FALSE, TEXT, unknown } QuestionType;

Question* questions = NULL;
int questionCount = 0;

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

static QuestionType parseType(char** lines, int count, Question* question, int inputNumber) {
    const char* value = NULL;
    int numTypes = 0;
    for (int i = 0; i < count; i++) {
        if (startsWithIgnoreCase(lines[i], "TYPE:")) {
            numTypes++;
            value = lines[i] + 5;
        }
    }
    if (numTypes != 1) {
        fprintf(stderr, "Missing or repeated type in question %d\n", inputNumber);
        return unknown;
    }

    while (isspace((unsigned char)*value)) value++;
    size_t length = strlen(value);
    while (length > 0 && isspace((unsigned char)value[length - 1])) length--;
    char type[QUESTION_TYPE_SIZE];
    if (length == 0 || length >= sizeof(type)) {
        fprintf(stderr, "Invalid type in question %d\n", inputNumber);
        return unknown;
    }
    memcpy(type, value, length);
    type[length] = '\0';

    QuestionType result = unknown;
    if (compareStringsIgnoreCase(type, "SINGLE")) result = SINGLE;
    else if (compareStringsIgnoreCase(type, "MULTIPLE")) result = MULTIPLE;
    else if (compareStringsIgnoreCase(type, "TRUE_FALSE")) result = TRUE_FALSE;
    else if (compareStringsIgnoreCase(type, "TEXT")) result = TEXT;

    if (result == unknown) {
        fprintf(stderr, "Invalid type in question %d\n", inputNumber);
        return unknown;
    }
    snprintf(question->type, sizeof(question->type), "%s", type);
    return result;
}

static bool copyTextField(char* destination, size_t capacity, const char* value) {
    while (isspace((unsigned char)*value)) value++;
    size_t length = strcspn(value, LINE_ENDING_CHARS);
    if (length == 0 || length >= capacity) return false;
    memcpy(destination, value, length);
    destination[length] = '\0';
    return true;
}

static bool parseAnswer(Question* question, QuestionType type, const char* value) {
    while (isspace((unsigned char)*value)) value++;

    switch (type) {
    case TEXT: {
        if (!copyTextField(question->textAnswer, sizeof(question->textAnswer), value)) return false;
        question->numAnswers = 1;
        return true;
    }
    case TRUE_FALSE: {
        char token[6];
        int consumed = 0;
        if (sscanf(value, "%5s %n", token, &consumed) != 1 || value[consumed] != '\0') return false;
        if (compareStringsIgnoreCase(token, "TRUE")) {
            question->boolAnswer = true;
        }
        else if (compareStringsIgnoreCase(token, "FALSE")) {
            question->boolAnswer = false;
        }
        else {
            return false;
        }
        question->numAnswers = 1;
        return true;
    }
    case SINGLE:
    case MULTIPLE:
        break;
    default:
        return false;
    }

    int answers[MAX_OPTIONS];
    int numAnswers = 0;
    do {
        char* end;
        errno = 0;
        long answer = strtol(value, &end, 10);
        if (end == value || errno == ERANGE || answer < 1 || answer > INT_MAX || answer > question->numOptions || numAnswers >= MAX_OPTIONS) {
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
        if (type != MULTIPLE || *end != ',') {
            return false;
        }
        value = end + 1;
    } while (true);
}

static bool parseAndAppendQuestion(char** text, int count, int inputNumber) {
    Question candidate;
    memset(&candidate, 0, sizeof(candidate));
    Question* question = &candidate;
    QuestionType type = parseType(text, count, question, inputNumber);
    if (type == unknown) return false;

    const char* answerValue = NULL;
    bool hasText = false;
    for (int i = 0; i < count; i++) {
        const char* line = text[i];
        if (startsWithIgnoreCase(line, "TEXT:")) {
            if (hasText || !copyTextField(question->text, sizeof(question->text), line + 5)) {
                fprintf(stderr, "Empty, repeated, or too long TEXT in question %d\n", inputNumber);
                return false;
            }
            hasText = true;
        }
        else if (startsWithIgnoreCase(line, "OPTION:")) {
            if (question->numOptions >= MAX_OPTIONS) {
                fprintf(stderr, "Too many options in question %d\n", inputNumber);
                return false;
            }
            if (!copyTextField(question->options[question->numOptions], QUESTION_TEXT_SIZE, line + 7)) {
                fprintf(stderr, "Empty or too long OPTION in question %d\n", inputNumber);
                return false;
            }
            question->numOptions++;
        }
        else if (startsWithIgnoreCase(line, "ANSWER:")) {
            if (answerValue != NULL) {
                fprintf(stderr, "Repeated ANSWER in question %d\n", inputNumber);
                return false;
            }
            answerValue = line + 7;
        }
    }
    if (!hasText) {
        fprintf(stderr, "Missing TEXT in question %d\n", inputNumber);
        return false;
    }
    if (answerValue == NULL || !parseAnswer(question, type, answerValue)) {
        fprintf(stderr, "Missing or invalid %s answer in question %d\n", question->type, inputNumber);
        return false;
    }

    Question* grown = (Question*)realloc(questions, (size_t)(questionCount + 1) * sizeof(Question));
    if (grown == NULL) {
        fprintf(stderr, "Memory allocation failed while parsing question %d\n", inputNumber);
        return false;
    }
    questions = grown;
    questions[questionCount++] = candidate;
    return true;
}

static void freeLines(char** lines, int count) {
    for (int i = 0; i < count; i++) free(lines[i]);
    free(lines);
}

bool parseQuestions(FILE* file) {
    if (file == NULL) return false;
    char line[INPUT_LINE_SIZE];
    bool success = true;
    bool inQuestionBlock = false;
    bool invalidBlock = false;
    char** lines = NULL;
    int count = 0;
    int inputNumber = 0;

    while (fgets(line, sizeof(line), file)) {
        if (strchr(line, LINE_FEED) == NULL && !feof(file)) {
            int next = fgetc(file);
            if (next != EOF) {
                while (next != LINE_FEED && next != EOF) next = fgetc(file);
                if (inQuestionBlock) invalidBlock = true;
                continue;
            }
        }
        if (startsWithIgnoreCase(line, "[QUESTION]")) {
            if (inQuestionBlock) {
                fprintf(stderr, "Unfinished question %d; skipping\n", inputNumber);
                success = false;
                freeLines(lines, count);
                lines = NULL;
                count = 0;
            }
            inputNumber++;
            inQuestionBlock = true;
            invalidBlock = false;
        }
        else if (startsWithIgnoreCase(line, "[END]")) {
            if (!inQuestionBlock) continue;
            if (invalidBlock) {
                fprintf(stderr, "Line too long in question %d; skipping\n", inputNumber);
                success = false;
            }
            else if (!parseAndAppendQuestion(lines, count, inputNumber)) {
                fprintf(stderr, "Skipping question %d\n", inputNumber);
                success = false;
            }
            freeLines(lines, count);
            lines = NULL;
            count = 0;
            inQuestionBlock = false;
        }
        else if (inQuestionBlock && !invalidBlock) {
            const char* value = line;
            while (isspace((unsigned char)*value)) value++;
            if (*value == '\0') continue;
            char** grown = (char**)realloc(lines, (size_t)(count + 1) * sizeof(char*));
            if (grown == NULL) {
                freeLines(lines, count);
                fprintf(stderr, "Memory allocation failed while parsing question %d\n", inputNumber);
                return false;
            }
            lines = grown;
            lines[count] = (char*)malloc(strlen(line) + 1);
            if (lines[count] == NULL) {
                freeLines(lines, count);
                fprintf(stderr, "Memory allocation failed while parsing question %d\n", inputNumber);
                return false;
            }
            snprintf(lines[count], strlen(line) + 1, "%s", line);
            count++;
        }
    }
    if (inQuestionBlock) {
        fprintf(stderr, "Unfinished question %d; skipping\n", inputNumber);
        success = false;
    }
    if (ferror(file)) {
        fprintf(stderr, "Error reading questions\n");
        success = false;
    }
    if (inputNumber == 0) {
        fprintf(stderr, "No questions found\n");
        success = false;
    }
    freeLines(lines, count);
    return success;
}