#include "rating_api.h"
#include "http_client.h"
#include "json_parser.h"

int fetch_rating_history(const char *handle, RatingChange **history) 
{
    char url[256];
    snprintf(url, sizeof(url), "https://codeforces.com/api/user.rating?handle=%s", handle);
    char *json_str = http_get(url);
    if (!json_str) return -1;

    cJSON *root = cJSON_Parse(json_str);
    int cnt = -1;
    if (root) 
    {
        cJSON *status = cJSON_GetObjectItemCaseSensitive(root, "status");
        cJSON *result = cJSON_GetObjectItemCaseSensitive(root, "result");
        if (status && strcmp(status->valuestring, "OK") == 0 && result && cJSON_IsArray(result)) 
        {
            cnt = cJSON_GetArraySize(result);
            *history = (RatingChange*)malloc(sizeof(RatingChange) * cnt);
            for (int i = 0; i < cnt; i++) 
            {
                cJSON *item = cJSON_GetArrayItem(result, i);
                (*history)[i].contestId = get_int_field(item, "contestId");
                strncpy((*history)[i].contestName, get_string_field(item, "contestName"), sizeof((*history)[i].contestName)-1);
                (*history)[i].rank = get_int_field(item, "rank");
                (*history)[i].oldRating = get_int_field(item, "oldRating");
                (*history)[i].newRating = get_int_field(item, "newRating");
                (*history)[i].ratingUpdateTime = get_int_field(item, "ratingUpdateTimeSeconds");
            }
        }
        cJSON_Delete(root);
    }
    free(json_str);
    return cnt;
}