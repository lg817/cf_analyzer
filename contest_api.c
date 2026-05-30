#include "contest_api.h"
#include "http_client.h"
#include "json_parser.h"

int fetch_contest_list(Contest **contests) 
{
    char *json_str = http_get("https://codeforces.com/api/contest.list");
    if (!json_str) return -1;

    cJSON *root = cJSON_Parse(json_str);
    int cnt = -1;
    if (root) 
    {
        cJSON *status = cJSON_GetObjectItemCaseSensitive(root, "status");
        cJSON *result = cJSON_GetObjectItemCaseSensitive(root, "result");
        if (status && strcmp(status->valuestring, "OK") == 0 && result && cJSON_IsArray(result)) 
        {
            int size = cJSON_GetArraySize(result);
            Contest *arr = (Contest*)malloc(sizeof(Contest) * size);
            cnt = 0;
            for (int i = 0; i < size; i++) 
            {
                cJSON *item = cJSON_GetArrayItem(result, i);
                const char *phase = get_string_field(item, "phase");
                if (strcmp(phase, "FINISHED") != 0) continue;  // 只取已结束比赛
                arr[cnt].id = get_int_field(item, "id");
                strncpy(arr[cnt].name, get_string_field(item, "name"), sizeof(arr[cnt].name)-1);
                arr[cnt].startTimeSeconds = get_int_field(item, "startTimeSeconds");
                arr[cnt].durationSeconds = get_int_field(item, "durationSeconds");
                cnt++;
            }
            *contests = arr;
        }
        cJSON_Delete(root);
    }
    free(json_str);
    return cnt;
}