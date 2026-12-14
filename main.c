#include <stdio.h>

typedef struct User_input {
  char *string;
  int status;
} user_input;

user_input meh_read(void) {
  int line_count = 1024;
  char *line_from_user = malloc(sizeof(char) * line_count);
  if (line_from_user == NULL) {
    fprintf(stderr, "Allocation error: %s\n", strerror(errno));
    return (user_input){.string = NULL, .status = 1};
  }
  int char_check;
  int position = 0;
  while (1) {
    char_check = getchar();

    if (position >= line_count) {
      line_count *= 2;
      char *tmp = realloc(line_from_user, line_count);
      if (tmp == NULL) {
        fprintf(stderr, "Allocation error: %s\n", strerror(errno));
        free(line_from_user);
        return (user_input){.string = NULL, .status = 1};
      }
      line_from_user = tmp;
    }
    if (position == 0 && char_check == EOF) {
      free(line_from_user);
      return (user_input){.string = NULL, .status = -1};
    }
    if (char_check == EOF || char_check == '\n') {
      line_from_user[position] = '\0';
      return (user_input){.string = line_from_user, .status = 0};
    } else {
      line_from_user[position] = char_check;
      position++;
    }
  }
}

int meh_loop(void) {
  user_input line_read = {.string = NULL, .status = 0};
  char **args = NULL;
  int status = 1;

  do {
    printf("Meh: ");
    line_read = meh_read();
    if (line_read.string == NULL) {
      if (line_read.status == 1) {
        return 1;
      }
      if (line_read.status == -1) {
        return 0;
      }
    }
    if (strcmp(line_read.string, "") == 0) {
      free(line_read.string);
      line_read.string = NULL;
      status = 1;
      continue;
    }
    args = meh_split(line_read.string);
    status = meh_launch(args);
    free(line_read.string);
    free(args);
  } while (status);
  return status;
}

int main(int argc, char **argv) {
  // load config files

  int check_status;
  check_status = meh_loop();
  if (check_status == 1) {
    return EXIT_FAILURE;
  }

  // shutdown/cleanup

  return EXIT_SUCCESS;
}
