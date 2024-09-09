#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>


char **tokenize_args(char *args, int *num_tokens);

char *check_path(char *cmd);

int _feof(void);

int _isspace(int c);

int count_tokens(char *line);

int is_absolute(char *path);

void _free(void *ptr);

void sanitize_input(char *input);

void trim_input(char *input);
