#include "submission_api.h"
#include "http_client.h"
#include "json_parser.h"

int fetch_all_submissions(const char *handle, Submission **submissions) 
{
    int capacity = 50000;   // 足够大，若不够会动态扩展
    int total = 0;
    Submission *arr = (Submission*)malloc(sizeof(Submission) * capacity);
    if (!arr) return -1;

    int from = 1;
    while (1)
    {
        char url[256];
        snprintf(url, sizeof(url), "https://codeforces.com/api/user.status?handle=%s&from=%d&count=1000", handle, from);
        char *json_str = http_get(url);
        if (!json_str) break;

        cJSON *root = cJSON_Parse(json_str);
        if (!root) 
        {
            free(json_str);
            break;
        }
        cJSON *status = cJSON_GetObjectItemCaseSensitive(root, "status");
        cJSON *result = cJSON_GetObjectItemCaseSensitive(root, "result");
        if (status && strcmp(status->valuestring, "OK") == 0 && result && cJSON_IsArray(result))
        {
            int size = cJSON_GetArraySize(result);
            if (size == 0) 
            {
                cJSON_Delete(root);
                free(json_str);
                break;
            }
            for (int i = 0; i < size && total < capacity; i++) 
            {
                cJSON *item = cJSON_GetArrayItem(result, i);
                cJSON *problem = cJSON_GetObjectItemCaseSensitive(item, "problem");
                if (!problem) continue;
                arr[total].contestId = get_int_field(problem, "contestId");
                strncpy(arr[total].problemIndex, get_string_field(problem, "index"), sizeof(arr[total].problemIndex)-1);
                strncpy(arr[total].problemName, get_string_field(problem, "name"), sizeof(arr[total].problemName)-1);
                arr[total].problemRating = get_int_field(problem, "rating");
                arr[total].creationTime = get_int_field(item, "creationTimeSeconds");
                strncpy(arr[total].verdict, get_string_field(item, "verdict"), sizeof(arr[total].verdict)-1);
                total++;
            }
            from += size;
        } 
        else 
        {
            cJSON_Delete(root);
            free(json_str);
            break;
        }
        cJSON_Delete(root);
        free(json_str);
    }

    *submissions = arr;
    return total;
}