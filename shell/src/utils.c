#include "utils.h"
#include <ctype.h>

char* trim_whitespace(char *str) {
    char *end;
    
    
    while (isspace((unsigned char)*str)) str++;
    
    if (*str == 0) return str;
    
    
    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) end--;
    
    end[1] = '\0';
    return str;
}

void get_display_path(char *display_path) {
    size_t home_len = strlen(home_dir);
    size_t current_len = strlen(current_dir);
    
    if (current_len >= home_len && 
        strncmp(current_dir, home_dir, home_len) == 0) {
        if (current_len == home_len) {
            strcpy(display_path, "~");
        } else if (current_dir[home_len] == '/') {
            snprintf(display_path, MAX_PATH, "~%s", current_dir + home_len);
        } else {
            strcpy(display_path, current_dir);
        }
    } else {
        strcpy(display_path, current_dir);
    }
}
