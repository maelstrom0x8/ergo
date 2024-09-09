#include "util.h"
#include "constants.h"

#include <ctype.h>

#define BUFFSIZE 1024

/**
 * _feof - Checks EOF status
 * Return: int
 */

int _feof(void) {
  int c = fgetc(stdin);

  if (c == EOF) {
    return (1);
  } else {
    ungetc(c, stdin);
    return (0);
  }
}

/**
 * _free - Deallocates memory
 * @ptr: Pointer
 */
void _free(void *ptr) {
  if (ptr != NULL) {
    free(ptr);
  }
}

/**
 * count_tokens - Count the number of tokens in a string
 * @line: The string to count tokens in
 * Return: The number of tokens in the string
 */

int count_tokens(char *line) {
  char *token;
  int count;

  count = 0;
  token = strtok(line, " \n");
  while (token != NULL) {
    count++;
    token = strtok(NULL, " \n");
  }
  return (count);
}

/**
 * tokenize_args - Tokenize a string into an array of tokens
 * @line: The string to tokenize
 * @num_tokens: The number of tokens which is returned to
 * the caller
 * Return: An array of tokens
 */

char **tokenize_args(char *line, int *num_tokens) {
  int bufsize;
  char **args;
  char *token;

  bufsize = MAX_ARGS;
  args = malloc(bufsize * sizeof(char *));
  token = strtok(line, " \n");
  (*num_tokens) = 0;
  while (token != NULL) {
    args[*num_tokens] = strdup(token);
    (*num_tokens)++;
    token = strtok(NULL, " \n");
  }
  args[*num_tokens] = NULL;

  return (args);
}

/**
 * trim_input - Trims a string
 * @input: String
 */

void trim_input(char *input) {
  if (input != NULL) {
    size_t len = strlen(input);

    if (len > 0 && input[len - 1] == '\n') {
      input[len - 1] = '\0';
    }
  }
}

/**
 * sanitize_input - Sanitizes input
 * @input: Input
 */
void sanitize_input(char *input) {
  char *src;

  char *dest = input;
  int prev_space = 0;

  for (src = input; *src != '\0'; ++src) {
    if (isspace((unsigned char)*src)) {
      if (!prev_space) {
        *dest++ = ' ';
        prev_space = 1;
      }
    } else {
      *dest++ = *src;
      prev_space = 0;
    }
  }

  *dest = '\0';
}

/**
 * check_path - A function that checks if a command is
 * in the PATH environment variable.
 * @command: A string representing the command to check.
 * Return: A string representing the full path of the
 * command if it is found in PATH, otherwise NULL.
 */
char *check_path(char *command) {
  char *path_copy;
  char *dir;

  char *path = getenv("PATH");

  if (path == NULL) {
    printf("Error: PATH environment variable not found.\n");
    return (NULL);
  }

  path_copy = strdup(path);
  dir = strtok(path_copy, ":");

  while (dir != NULL) {
    char command_path[4096];

    snprintf(command_path, sizeof(command_path), "%s/%s", dir, command);

    if (access(command_path, X_OK) == 0) {
      free(path_copy);
      return (strdup(command_path));
    }

    dir = strtok(NULL, ":");
  }

  free(path_copy);
  return (NULL);
}

/**
 * is_absolute - Checks if a path is absolute
 * @path: Path supplied to function
 * Return: O if true or 1 if false
 */
int is_absolute(char *path) {
  if (path[0] == '/')
    return (0);
  else
    return (1);
}
