#include <stdio.h>

typedef struct User_input {
  char *string;
  int status; // 1 - allocation error, -1 - call to close program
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

typedef struct Split_input {
  char **argv;
  int status;
} split_input;

split_input meh_split(char *string) {
  char **arguments = NULL;
  size_t count = 0;
  size_t position_start = 0;
  size_t position_end = 0;
  while (string[position_start] != '\0') {
    if (isspace((unsigned char)string[position_start])) {
      position_start++;
      continue;
    }
    else {
      position_end = position_start + 1;
      while(!isspace((unsigned char)string[position_end]) && string[position_end] != '\0') {
        position_end++;
      }
      char *argument = malloc(sizeof(char) * (position_end - position_start + 1));
      if (argument == NULL) {
        fprintf(stderr, "Allocation error: %s\n", strerror(errno));
        for (size_t i = 0; i < count; ++i) {
          free(arguments[i]);
        }
        free(arguments);
        return (split_input){.argv = NULL, .status = 1};
      }
      memcpy(argument, string + position_start, position_end - position_start);
      argument[position_end - position_start] = '\0';
      char **tmp = realloc(arguments, sizeof(char *) * (2 + count));
      if (tmp == NULL) {
        fprintf(stderr, "Allocation error: %s\n", strerror(errno));
        for (size_t i = 0; i < count; ++i) {
          free(arguments[i]);
        }
        free(arguments);
        free(argument);
        return (split_input){.argv = NULL, .status = 1};
      }
      tmp[count] = argument;
      tmp[count+1] = NULL;
      arguments = tmp;
      argument = NULL;
      count++;
      position_start = position_end;
    }
  }
  return (split_input){.argv = arguments, .status = 0};
}

int meh_loop(void) {
  user_input line_read = {.string = NULL, .status = 0};
  split_input args = {.argv = NULL, .status = 0};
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
    args = meh_split(line_read.string);
    if (args.argv == NULL && args.status == 0) {
      free(line_read.string);
      line_read.string = NULL;
      status = 1;
      continue;
    }
    if (args.status == 1) {
      free(line_read.string);     
      return 1;
    }
    status = meh_launch(args.argv);
    free(line_read.string);
    size_t count = 0;
    while (args.argv[count] != NULL) {
      free(args.argv[count]);
      count++;
    }
    free(args.argv);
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
