#include "json_parser.h"

int get_int_field(cJSON *obj, const char *key)
{   
    cJSON *item = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (item && item->type == cJSON_Number)
        return item->valueint;
    return 0;
}

const char* get_string_field(cJSON *obj, const char *key) 
{
    cJSON *item = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (item && item->type == cJSON_String)
        return item->valuestring;
    return "";
}