#ifndef QUESTIONPARSER_H
#define QUESTIONPARSER_H

#include <stdbool.h>
#include <stdio.h>

typedef struct Question {
  char type[20];
  char text[256];
  char options[10][256]; // Assuming a maximum of 10 options
  int answer[10];        // SINGLE / MULTIPLE: option numbers starting at 1
  char textAnswer[256];  // TEXT
  bool boolAnswer;       // TRUE_FALSE
  int numOptions;
  int numAnswers; // Numeric answer count; 1 for TEXT or TRUE_FALSE
} Question;
extern Question *questions;
extern int questionCount;

void getParseQuestion(char **text, int count);
void parseQuestions(FILE *file);
bool parseAnswer(Question *question, const char *value);

#endif
