#include "alias.h"

/**
 * add_alias - Adds an alias to the shell
 * @aliasct: Alias info object
 * @alias: New alias to be added
 * Return: int
 */
int add_alias(alias_ct *aliasct, alias_t alias) {
  int i;
  int *countPtr = &(aliasct->alias_count);

  for (i = 0; i < ALIAS_MAX_LIMIT; i++) {
    if ((strlen(aliasct->aliases[i].name) == 0) ||
        (aliasct->aliases[i].name == NULL)) {
      aliasct->aliases[i] = alias;
      (*countPtr)++;
      break;
    }
  }
  return (SS_OK);
}

/**
 * find_alias - Searches for an alias stored in the shell
 * @aliasct: Alias info object
 * @name: Name of the alias
 * Return: Pointer to the alias if found or NULL
 */
alias_t *find_alias(alias_ct *aliasct, char *name) {
  int i;
  int count = aliasct->alias_count;

  for (i = 0; i < count; i++) {
    if (strcmp((aliasct->aliases)[i].name, name) == 0) {
      return (&aliasct->aliases[i]);
    }
  }
  return (NULL);
}

/**
 * print_aliases - Prints all aliases
 * @alias_info: Alias info object
 */
void print_aliases(alias_ct *alias_info) {
  int i;
  int count = alias_info->alias_count;

  for (i = 0; i < count; i++) {
    printf("alias %s=\'%s\'\n", alias_info->aliases[i].name,
           alias_info->aliases[i].value);
  }
}

/**
 * create_alias - Creates an alias object
 * @arg: String argument
 * Return: An alias object
 */
alias_t create_alias(char *arg) {
  alias_t new_alias;
  char *value, *eq, *singlestart, *doublestart;
  char buffer[225];

  memset(&new_alias, 0, sizeof(alias_t));
  if (arg == NULL || strlen(arg) == 0)
    return (new_alias);
  eq = strchr(arg, '=');

  if (eq != NULL) {
    strncpy(new_alias.name, arg, (eq - arg));
  } else {
    strcpy(new_alias.name, arg);
    strcpy(new_alias.value, "");
    return (new_alias);
  }
  value = eq + 1;

  if (value != NULL)
    strncpy(new_alias.name, arg, (eq - arg));
  singlestart = strchr(eq + 1, '\'');
  doublestart = strchr(eq + 1, '\"');

  if (singlestart != NULL && is_enclosed(singlestart, '\'') == 0) {
    get_enclosed_string(singlestart, buffer, '\'');
    strcpy(new_alias.value, buffer);
    return (new_alias);
  } else if (doublestart != NULL && is_enclosed(doublestart, '\"') == 0) {
    get_enclosed_string(doublestart, buffer, '\"');
    strcpy(new_alias.value, buffer);
    return (new_alias);
  }
  strcpy(new_alias.value, value);
  return (new_alias);
}

/**
 * set_alias - Overwrites and existing alias
 * @aliasct: Alias info object
 * @alias: Alias object with existing name and new value
 * Return: int
 */
int set_alias(alias_ct *aliasct, alias_t alias) {
  int i;
  int count = aliasct->alias_count;

  for (i = 0; i < count; i++) {
    if (strcmp(aliasct->aliases[i].name, alias.name) == 0) {
      aliasct->aliases[i] = alias;
      return (0);
    }
  }
  return (1);
}

/**
 * print_alias - Searches for and prints an alias
 * @aliasct: Alias info object
 * @name: Name of the alias
 * Return: int
 */
int print_alias(alias_ct *aliasct, char *name) {
  alias_t *alias = find_alias(aliasct, name);

  if (alias == NULL) {
    printf("hsh: alias: %s: not found\n", name);
    return (SS_OK);
  }
  printf("alias: %s=\'%s\'\n", alias->name, alias->value);
  return (SS_OK);
}

/**
 * tokenize_alias_arg - Tokenizes the argument passed to the alias
 * command
 * @input_string: The arguement string
 * @num_tokens: Address to store the number of tokens
 * Return: Array of strings
 */
char **tokenize_alias_arg(char *input_string, size_t *num_tokens) {
  char **tokens;
  size_t token_count = 0;
  int within_quotes = 0;
  char *current = input_string;
  size_t token_index = 0;

  while (*current != '\0') {
    if (*current == '\'' || *current == '\"')
      within_quotes = !within_quotes;
    else if (*current == ' ' && !within_quotes)
      token_count++;
    current++;
  }
  token_count++;
  tokens = (char **)malloc(token_count * sizeof(char *));

  if (tokens == NULL) {
    *num_tokens = 0;
    return (NULL);
  }

  within_quotes = 0;
  current = input_string;
  tokens[token_index++] = (char *)current;

  while (*current != '\0') {
    if (*current == '\'' || *current == '\"')
      within_quotes = !within_quotes;
    else if (*current == ' ' && !within_quotes) {
      *current = '\0';
      tokens[token_index++] = (char *)(current + 1);
    }
    current++;
  }
  *num_tokens = token_count;
  return (tokens);
}

/**
 * get_distance - Calculate the distance between pointers
 * @first: First pointer, expected to be before the last pointer
 * @last: Last pointer
 * Return: The distance
 */
size_t get_distance(const char *first, const char *last) {
  return ((last - first) - 1);
}

/**
 * is_enclosed - Checks if a string is enclosed by a character
 * @string: String
 * @c: Character
 * Return: int
 */
int is_enclosed(char *string, char c) {
  char *first = strchr(string, c);
  char *last = strchr(first + 1, c);

  if ((first != NULL && last != NULL) && (first != last)) {
    return (0);
  } else {
    return (1);
  }
}

/**
 * get_enclosed_string - Gets the string enclosed in the
 * specified character
 * @string: String
 * @buffer: Buffer to store the extracted result
 * @c: Character
 * Return: int
 */
int get_enclosed_string(char *string, char *buffer, char c) {
  char *first = strchr(string, c);
  char *last = strchr(first + 1, c);
  size_t len = get_distance(first, last);

  char *begin = first + 1;

  strncpy(buffer, begin, len);
  buffer[len] = '\0';
  return (1);
}

/**
 * is_pair - Checks if a string is in the form key=value
 * @pair: String
 * Return: int
 */
int is_pair(char *pair) {
  char *delim = strchr(pair, '=');

  if (delim != NULL)
    return (0);
  return (1);
}
