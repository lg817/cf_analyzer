#ifndef JSON_PARSER_H
#define JSON_PARSER_H

#include "cJSON.h"

int get_int_field(cJSON *obj, const char *key);
const char* get_string_field(cJSON *obj, const char *key);

#endif