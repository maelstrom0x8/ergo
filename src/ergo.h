#pragma once

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>

#include "command.h"
#include "constants.h"
#include "types.h"


void init_shell(shell_t **shell, int argc, char **argv);

int main_loop(shell_t *shell);

void cleanup(shell_t *shell);

int render_shell(shell_t *shell);

void _non_interactive(shell_t *shell);
