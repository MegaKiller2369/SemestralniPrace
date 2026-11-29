#ifndef QUESTIONPARSER_H
#define QUESTIONPARSER_H

#include <stdbool.h>
#include <stdio.h>

#define MAX_OPTIONS 10
#define QUESTION_TEXT_SIZE 256
#define QUESTION_TYPE_SIZE 20
#define INPUT_LINE_SIZE 512

typedef struct Question {
	char type[QUESTION_TYPE_SIZE];
	char text[QUESTION_TEXT_SIZE];
	char options[MAX_OPTIONS][QUESTION_TEXT_SIZE];
	int answer[MAX_OPTIONS];
	char textAnswer[QUESTION_TEXT_SIZE];
	bool boolAnswer;
	int numOptions;
	int numAnswers;
} Question;

extern Question* questions;
extern int questionCount;

bool parseQuestions(FILE* file);

#endif