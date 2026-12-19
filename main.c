#include <ctype.h>
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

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

typedef enum { QUOTE_NONE, QUOTE_SINGLE, QUOTE_DOUBLE } Quote_state;

split_input meh_split(char *string) {
  char **argument = NULL;
  int arg_count = 0;
  size_t index = 0;
  Quote_state qstate = QUOTE_NONE;
  bool slash = false;
  bool buffer_in = false;
  int buffer_length = 0;
  int buffer_capacity = 128;
  char *arg_buffer = malloc(buffer_capacity * sizeof(char));
  if (arg_buffer == NULL) {
    fprintf(stderr, "Allocation error: %s\n", strerror(errno));
    return (split_input){.argv = NULL, .status = 1};
  }

  while (string[index] != '\0') {
    if (buffer_length + 1 >= buffer_capacity) {
      buffer_capacity *= 2;
      char *new_buf = realloc(arg_buffer, buffer_capacity * sizeof(char));
      if (new_buf == NULL) {
        fprintf(stderr, "Allocation error: %s\n", strerror(errno));
        for (int i = 0; i < arg_count; i++) {
          free(argument[i]);
        }
        free(argument);
        free(arg_buffer);
        return (split_input){.argv = NULL, .status = 1};
      }
      arg_buffer = new_buf;
    }

    char c = string[index];

    if (slash == true) {
      arg_buffer[buffer_length] = c;
      buffer_length++;
      buffer_in = true;
      slash = false;
      index++;
      continue;
    }
    if (qstate == QUOTE_SINGLE) {
      if (c == '\'') {
        qstate = QUOTE_NONE;
      } else {
        arg_buffer[buffer_length++] = c;
        buffer_in = true;
      }
      index++;
      continue;
    }
    if (qstate == QUOTE_DOUBLE) {
      if (c == '\\') {
        slash = true;
      } else if (c == '"') {
        qstate = QUOTE_NONE;
      } else {
        arg_buffer[buffer_length++] = c;
        buffer_in = true;
      }
      index++;
      continue;
    }
    if (qstate == QUOTE_NONE) {
      if (c == '\\') {
        slash = true;
        buffer_in = true;
      } else if (c == '\'') {
        qstate = QUOTE_SINGLE;
        buffer_in = true;
      } else if (c == '"') {
        qstate = QUOTE_DOUBLE;
        buffer_in = true;
      } else if (isspace((unsigned char)c)) {
        if (buffer_in == true) {
          arg_buffer[buffer_length] = '\0';
          char **tmp = realloc(argument, sizeof(char *) * (2 + arg_count));
          if (tmp == NULL) {
            fprintf(stderr, "Allocation error\n");
            for (int i = 0; i < arg_count; i++) {
              free(argument[i]);
            }
            free(argument);
            free(arg_buffer);
            return (split_input){.argv = NULL, .status = 1};
          }
          argument = tmp;
          argument[arg_count] = arg_buffer;
          arg_count++;
          argument[arg_count] = NULL;
          arg_buffer = NULL;
          buffer_length = 0;
          buffer_in = false;
          buffer_capacity = 128;
          arg_buffer = malloc(buffer_capacity * sizeof(char));
          if (arg_buffer == NULL) {
            fprintf(stderr, "Allocation error\n");
            for (int i = 0; i < arg_count; i++) {
              free(argument[i]);
            }
            free(argument);
            return (split_input){.argv = NULL, .status = 1};
          }
        }
      } else {
        arg_buffer[buffer_length] = c;
        buffer_length++;
        buffer_in = true;
      }
    }
    index++;
  }
  if (slash == true || qstate != QUOTE_NONE) {
    fprintf(stderr, "Wrong Syntax\n");
    for (int i = 0; i < arg_count; i++) {
      free(argument[i]);
    }
    free(argument);
    free(arg_buffer);
    return (split_input){.argv = NULL, .status = 2};
  }
  if (buffer_in == true) {
    arg_buffer[buffer_length] = '\0';
    char **tmp = realloc(argument, sizeof(char *) * (2 + arg_count));
    if (tmp == NULL) {
      fprintf(stderr, "Allocation error\n");
      for (int i = 0; i < arg_count; i++) {
        free(argument[i]);
      }
      free(argument);
      free(arg_buffer);
      return (split_input){.argv = NULL, .status = 1};
    }
    argument = tmp;
    argument[arg_count] = arg_buffer;
    argument[arg_count + 1] = NULL;
  } else {
    free(arg_buffer);
  }
  return (split_input){.argv = argument, .status = 0};
}

int meh_launch(char **args) {
  pid_t pid, wpid;
  int status;

  pid = fork();
  if (pid == 0) {
    if (execvp(args[0], args) == -1) {
      perror("meh");
    }
    _exit(EXIT_FAILURE);
  } else if (pid < 0) {
    perror("meh");
  } else {
    while (true) {
      wpid = waitpid(pid, &status, 0);
      if (wpid == -1) {
        if (errno == EINTR) {
          continue;
        }
        perror("waitpid");
        return 1;
      }
      if (WIFEXITED(status) || WIFSIGNALED(status)) {
        break;
      }
    }
  }
  return 1;
}

int meh_cd(char **args) {
  const char *target = args[1];

  if (target == NULL) {
    target = getenv("HOME");
    if (target == NULL || target[0] == '\0') {
      fprintf(stderr, "meh: cd: HOME not set\n");
      return 1;
    }
  }

  if (chdir(target) != 0) {
    perror("meh: cd");
  }

  return 1;
}

extern const char *builtin_names[];
int meh_builtin_count(void);

int meh_help(char **args) {
  (void)args;

  printf("Meh shell\n");
  printf("Type external commands or built-ins and press Enter.\n");
  printf("Built-in commands:\n");

  for (int i = 0; i < meh_builtin_count(); ++i) {
    printf("  %s\n", builtin_names[i]);
  }

  return 1;
}

int meh_exit(char **args) {
  (void)args;
  return 0;
}

const char *builtin_names[] = {"cd", "help", "exit"};
int meh_builtin_count(void) { return sizeof(builtin_names) / sizeof(char *); }
int (*builtin_func[])(char **) = {&meh_cd, &meh_help, &meh_exit};

int meh_exec(char **args) {
  for (int i = 0; i < meh_builtin_count(); ++i) {
    if (strcmp(args[0], builtin_names[i]) == 0) {
      return builtin_func[i](args);
    }
  }
  return meh_launch(args);
}

int meh_loop(void) {
  user_input line_read = {.string = NULL, .status = 0};
  split_input args = {.argv = NULL, .status = 0};
  int status = 1;

  do {
    printf("Meh: ");
    fflush(stdout);
    line_read = meh_read();
    if (line_read.string == NULL) {
      if (line_read.status == 1) {
        return 1;
      }
      if (line_read.status == -1) {
        putchar('\n');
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
    if (args.status == 2) {
      free(line_read.string);
      line_read.string = NULL;
      status = 1;
      continue;
    }

    status = meh_exec(args.argv);

    free(line_read.string);
    line_read.string = NULL;
    size_t count = 0;
    while (args.argv[count] != NULL) {
      free(args.argv[count]);
      count++;
    }
    free(args.argv);
  } while (status);
  return 0;
}

int main() {
  // load config files

  int check_status;
  check_status = meh_loop();
  if (check_status == 1) {
    return EXIT_FAILURE;
  }

  // shutdown/cleanup

  return EXIT_SUCCESS;
}
