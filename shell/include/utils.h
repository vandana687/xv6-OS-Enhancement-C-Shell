#ifndef UTILS_H
#define UTILS_H

#include "shell.h"

char* trim_whitespace(char *str);
void get_display_path(char *display_path);
char* build_command_string(atomic_cmd_t *cmd);
int is_directory(const char *path);
int file_exists(const char *path);
void expand_tilde(const char *path, char *expanded);

#endif