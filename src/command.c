#include <libgen.h>
#include <limits.h>
#include <sys/wait.h>

#include "alias.h"
#include "command.h"
#include "ergo.h"
#include "util.h"

#include "command.h"

/**
 * init_cmd_list - Initializes the command list
 * @list: Command list
 * Return: int
 */
int init_cmd_list(cmd_list_t **list) {
  *list = (cmd_list_t *)malloc(sizeof(cmd_list_t));

  if (list == NULL)
    return (-1);

  (*list)->head = NULL;
  (*list)->size = 0;

  /* populate_commands(&list); */

  return (0);
}

/**
 * add_command - Adds a command to a list
 * @list: Command list
 * @name: Name of the command
 * @func: Command function
 */
void add_command(cmd_list_t *list, char *name, icommand_interface func) {
  cmd_node_t *node = (cmd_node_t *)malloc(sizeof(cmd_node_t));

  if (node != NULL) {
    node->cmd_ = (icmd_mapping *)malloc(sizeof(icmd_mapping));
    node->cmd_->command = (char *)malloc(sizeof(char) * (strlen(name) + 1));
    strcpy((char *)node->cmd_->command, name);
    node->cmd_->function = func;
    node->next = NULL;
  }

  if (list->head == NULL) {
    list->head = node;
  } else {
    cmd_node_t *current = list->head;

    while (current->next != NULL) {
      current = current->next;
    }
    current->next = node;
  }

  list->size++;
}

/**
 * clear_commands - Clears a command list
 * @list: Command list
 */
void clear_commands(cmd_list_t *list) {
  cmd_node_t *current;
  cmd_node_t *next;

  if (cmd_list_size(list) == 0)
    return;

  current = list->head;

  while (current != NULL) {
    next = current->next;
    free(current->cmd_->command);
    free(current->cmd_);
    free(current);
    current = next;
  }

  list->head = NULL;
  list->size = 0;
}

/**
 * find_command - Searches for a command in the command
 * list
 * @list: Command list
 * @name: Command name
 * Return: A command or NULL
 */
icmd_mapping *find_command(cmd_list_t *list, char *name) {
  cmd_node_t *current = list->head;

  while (current != NULL) {
    if (strcmp(current->cmd_->command, name) == 0) {
      return (current->cmd_);
    }
    current = current->next;
  }

  return (NULL);
}

/**
 * remove_command - Removes a command from a command
 * list
 * @list: Command list
 * @name: Command name
 */
void remove_command(cmd_list_t *list, char *name) {
  cmd_node_t *current = list->head;
  cmd_node_t *prev = NULL;

  while (current != NULL) {
    if (strcmp(current->cmd_->command, name) == 0) {
      if (prev == NULL)
        list->head = current->next;
      else
        prev->next = current->next;

      free(current);
      list->size--;
      return;
    }

    prev = current;
    current = current->next;
  }
}

/**
 * cmd_list_size - Size of a command list
 * @list: Command list
 * Return: The size of the list
 */
size_t cmd_list_size(cmd_list_t *list) {
  if (list == NULL)
    return (0);

  return (list->size);
}

/**
 * _setenv - Sets an environment variable
 * @args: Arguments
 * Return: int
 */

int _setenv(char **args) {
  if (args[1] == NULL || args[2] == NULL) {
    puts("setenv: invalid arguments");
    return (SS_CLOSE);
  }

  if (setenv(args[1], args[2], 1) != 0) {
    puts("setenv: failed to set environment variable");
    return (SS_CLOSE);
  }

  return (SS_CLOSE);
}

/**
 * _unsetenv - Unsets an environment variable
 * @args: Arguments
 * Return: int
 */
int _unsetenv(char **args) {
  if (unsetenv(args[1]) == -1)
    puts("unsetenv: failed to unset environment variable");
  return (SS_CLOSE);
}

/**
 * terminate - Terminates the program
 * @args: Arguments
 * Return: int
 */
int terminate(char **args) {
  UNUSED(args);
  puts("exit");
  exit(SS_OK);
  return (SS_OK);
}

/**
 * printenv - A function that prints the current environment variables.
 * @args: Arguments
 * Description: This function prints the current environment variables
 * to the standard output
 * using the environ global variable. It returns 0 if successful.
 * Return: An integer representing the status of the function execution.
 */

int printenv(char **args) {
  char **envp;

  UNUSED(args);
  envp = environ;

  while (*envp) {
    puts(*envp);
    puts("");
    envp++;
  }
  return (SS_CLOSE);
}

/**
 * populate_commands - Populates the command list
 * with the default commands
 * @list: Command list
 */
void populate_commands(cmd_list_t **list) {
  add_command(*list, "env", printenv);
  add_command(*list, "exit", terminate);
  add_command(*list, "setenv", _setenv);
  add_command(*list, "unsetenv", _unsetenv);
  add_command(*list, "cd", change_directory);
}

/**
 * run_command - A function that executes a command with given arguments.
 * @shell: Shell structure
 * @args: An array of strings representing the command and its arguments.
 * Return: int
 */

int run_command(shell_t *shell, char **args) {
  int status;

  status = handle_builtin(shell, args);

  if (status != SS_OK) {
    status = handle_external_command(args);
  }

  return (status);
}

/**
 * handle_builtin - Handles builtin commands
 * @shell: Global shell object
 * @args: Arguments
 * Return: int
 */
int handle_builtin(shell_t *shell, char **args) {
  icmd_mapping *cmd = find_command(shell->internal_cmd_list, args[0]);

  if (cmd != NULL) {
    return (cmd->function(args));
  }

  return (SS_CMD_ERR);
}

/**
 * handle_builtin_alias - Handle alias command
 * @shell: Global shell object
 * @args: Arguments
 * Return: int
 */
int handle_builtin_alias(shell_t *shell, char *args) {
  size_t i;
  char **tokens;
  alias_ct *aliases = &(shell->alias);
  size_t num_tokens = 0;

  if (args == NULL) {
    print_aliases(aliases);
    fflush(stdin);
    return (SS_CLOSE);
  }

  tokens = tokenize_alias_arg(args, &num_tokens);

  for (i = 0; i < num_tokens; ++i) {
    if (is_pair(tokens[i]) == 0) {
      alias_t alias = create_alias(tokens[i]);

      if (find_alias(&(shell->alias), alias.name) != NULL) {
        set_alias(&(shell->alias), alias);
      } else {
        add_alias(&(shell->alias), alias);
      }
    } else {
      print_alias(&(shell->alias), tokens[i]);
    }
  }
  free(tokens);
  return (SS_CLOSE);
}

/**
 * handle_external_command - Handles external commands
 * @args: Arguments
 * Return: int
 */
int handle_external_command(char **args) {
  int status;
  char *path;

  if (is_absolute(args[0]) == 0)
    path = strdup(args[0]);
  else
    path = check_path(args[0]);
  if (path == NULL) {
    printf("%s: command not found\n", args[0]);
    return (SS_CLOSE);
  } else {
    pid_t pid = fork();

    if (pid == 0) {
      char *envp[] = {NULL};

      if (execve(path, args, envp) == -1) {
        puts("./shell: No such file or directory");
        return (SS_CLOSE);
      }
    } else if (pid < 0) {
      puts("./shell: No such file or directory");
      return (SS_CLOSE);
    } else {
      waitpid(pid, &status, 0);
      free(path);
    }
    return (SS_CLOSE);
  }
}

/**
 * change_directory - This functions changes the
 * directory
 * @args: Arguments
 * Return: int
 */
int change_directory(char **args) {
  char current_directory[4096];
  char *new_directory;
  static char previous_directory[4096] = "";

  if (args[1] == NULL || strcmp(args[1], "") == 0)
    new_directory = getenv("HOME");
  else if (strcmp(args[1], "-") == 0)
    new_directory = previous_directory;
  else
    new_directory = (char *)args[1];
  if (new_directory == NULL) {
    puts("Error: Home directory not found.");
    return (SS_CMD_ERR);
  }

  if (getcwd(current_directory, sizeof(current_directory)) == NULL) {
    perror("getcwd");
    return (SS_CMD_ERR);
  }

  if (chdir(new_directory) != 0) {
    perror("chdir");
    return (SS_CMD_ERR);
  } else {
    char **arg = (char **)malloc(3 * sizeof(char *));

    arg[0] = NULL;
    arg[1] = "PWD";
    arg[2] = new_directory;
    _setenv(arg);
    strcpy(previous_directory, current_directory);
    free(arg);
  }
  return (SS_OK);
}
