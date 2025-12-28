#include "utils.h"
#include <stdlib.h>
#include <string.h>

char* qb_strdup(const char *str) {
    if (!str) return NULL;
    
    size_t len = strlen(str);
    char *copy = malloc(len + 1);
    if (!copy) return NULL;
    
    strcpy(copy, str);
    return copy;
}
