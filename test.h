#ifndef TEST_H
#define TEST_H

#include <stdbool.h>
#include "questionparser.h"

typedef struct TestResult {
    int totalQuestions;
    int answeredQuestions;
    int correctAnswers;
    bool completed;
} TestResult;


TestResult runTest(const Question* testQuestions, int count);

#endif