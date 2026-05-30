#include "user_api.h"
#include "http_client.h"
#include "json_parser.h"
#include <string.h>

int fetch_user_info(const char *handle, UserInfo *user) 
{
    char url[256];
    snprintf(url, sizeof(url), "https://codeforces.com/api/user.info?handles=%s", handle);
    char *json_str = http_get(url);
    if (!json_str) return -1;

    cJSON *root = cJSON_Parse(json_str);
    int ret = -1;
    if (root) {
        cJSON *status = cJSON_GetObjectItemCaseSensitive(root, "status");
        cJSON *result = cJSON_GetObjectItemCaseSensitive(root, "result");
        if (status && strcmp(status->valuestring, "OK") == 0 && result && cJSON_IsArray(result) && cJSON_GetArraySize(result) > 0) {
            cJSON *item = cJSON_GetArrayItem(result, 0);
            if (item) {
                strncpy(user->handle, get_string_field(item, "handle"), sizeof(user->handle)-1);
                user->rating = get_int_field(item, "rating");
                strncpy(user->rank, get_string_field(item, "rank"), sizeof(user->rank)-1);
                user->maxRating = get_int_field(item, "maxRating");
                user->registrationTime = get_int_field(item, "registrationTimeSeconds");
                user->contribution = get_int_field(item, "contribution");
                user->friendCount = get_int_field(item, "friendOfCount");
                strncpy(user->avatar, get_string_field(item, "avatar"), sizeof(user->avatar)-1);
                ret = 0;
            }
        }
        cJSON_Delete(root);
    }
    free(json_str);
    return ret;
}