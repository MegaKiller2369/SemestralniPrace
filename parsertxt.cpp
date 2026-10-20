#include <stdbool.h>
#include <stdio.h>
#include <string.h>

struct Question {
  char type[20];
  char text[256];
  char options[10][256]; // Assuming a maximum of 10 options
  int answer[10];        // Assuming a maximum of 10 answers
  int numOptions;
  int numAnswers;
};

void parseQuestions(FILE *file) {
  Question *questions = NULL; // Dynamic array to store questions

  char line[256]; // Buffer to read each line from the file
  bool inQuestionBlock = false;

  char **tmp =
      NULL;      // Temporary storage for lines in the current question block
  int count = 0; // Count of lines in the current question block

  for (line; fgets(line, sizeof(line), file);) {
    if (line[0] != '\n') { // Skip empty lines
      if (line == "[QUESTION]") {
        inQuestionBlock = true;
      } else if (line == "[END]") {
        inQuestionBlock = false;
        getParseQuestion(tmp, count, &questions);
        free(tmp);
        tmp = NULL;
        count = 0;
      } else if (inQuestionBlock) {
        *tmp = realloc(tmp, (count + 1) * sizeof(char *));
        tmp[count] = strdup(line);
        count++;
      } else {
        return; // Handle the case where the line is outside of a question block
      }
    }
  }
}
}

void getParseQuestion(char **text, int count, Question *question) {
  for (int i = 0; i < count; i++) {
    char *line = text[i];

    if (strstr(line, "TYPE") != NULL) {
      sscanf(line, "TYPE: %s", question->type);
    } else if (strstr(line, "TEXT") != NULL) {
      sscanf(line, "TEXT: %[^\n]", question->text);
      question->numOptions++;
    } else if (strstr(line, "OPTION") != NULL) {
      sscanf(line, "OPTION: %[^\n]", question->options[question->numOptions]);
      question->numOptions++;
    } else if (strstr(line, "ANSWER") != NULL) {
      sscanf(line, "ANSWER: %[^\n]", question->answer[question->numAnswers]);
      question->numAnswers++;
    } else {
      // Default: do nothing
    }
  }

  int main() {
    FILE *file = fopen("test1.txt", "r");
    if (file == NULL) {
      perror("Error opening file");
      return 1;
    }

    parseQuestions(file);
    printf("Parsed questions successfully.\n");

    fclose(file);
    return 0;
  }
