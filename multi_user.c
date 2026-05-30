#include "multi_user.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int read_user_list(const char *filename, char ***handles, int *count) 
{
    FILE *fp = fopen(filename, "r");
    if (!fp) return -1;
    char line[128];
    int cap = 100;
    *handles = (char**)malloc(sizeof(char*) * cap);
    *count = 0;
    while (fgets(line, sizeof(line), fp)) 
    {
        line[strcspn(line, "\n")] = '\0';
        if (strlen(line) == 0) continue;
        if (*count >= cap) 
        {
            cap *= 2;
            *handles = (char**)realloc(*handles, sizeof(char*) * cap);
        }
        (*handles)[*count] = strdup(line);
        (*count)++;
    }
    fclose(fp);
    return 0;
}

void generate_index_page(const char *output_file, char **handles, int count, UserInfo *users, UserSummary *summaries) 
{
    FILE *fp = fopen(output_file, "w");
    if (!fp) return;

    // 读取 users.txt 
    char **userList = NULL;
    int userCount = 0;
    FILE *uf = fopen("users.txt", "r");
    if (uf) 
    {
        char line[128];
        while (fgets(line, sizeof(line), uf)) 
        {
            line[strcspn(line, "\n")] = '\0';
            if (strlen(line) == 0) continue;
            userCount++;
            userList = (char**)realloc(userList, sizeof(char*) * userCount);
            userList[userCount-1] = strdup(line);
        }
        fclose(uf);
    }

    fprintf(fp,
        "<!DOCTYPE html>\n"
        "<html><head><meta charset=\"UTF-8\">\n"
        "<title>Codeforces 多用户报告索引</title>\n"
        "<style>\n"
        "body { font-family: Arial, sans-serif; margin: 30px; }\n"
        "table { width: 100%%; border-collapse: collapse; }\n"
        "th, td { border: 1px solid #ddd; padding: 10px; text-align: left; }\n"
        "th { background-color: #4CAF50; color: white; }\n"
        "tr:nth-child(even) { background-color: #f2f2f2; }\n"
        "a { text-decoration: none; color: #007bff; }\n"
        "a:hover { text-decoration: underline; }\n"
        ".search-box { margin-bottom: 20px; padding: 10px; background: #f8f9fa; border-radius: 8px; display: flex; gap: 10px; align-items: center; }\n"
        ".search-box input { flex: 1; padding: 8px; font-size: 16px; border: 1px solid #ccc; border-radius: 4px; }\n"
        ".search-box button { padding: 8px 16px; background: #007bff; color: white; border: none; border-radius: 4px; cursor: pointer; }\n"
        ".search-box button:hover { background: #0056b3; }\n"
        "</style>\n"
        "</head><body>\n"
        "<h1>Codeforces 用户报告列表</h1>\n"
        "<table>\n"
        "<tr><th>用户名</th><th>当前等级分</th><th>头衔</th><th>比赛次数</th><th>最高等级分</th><th>近180天参赛</th><th>近180天最高分</th></tr>\n"
    );

    for (int i = 0; i < count; i++) 
    {
        const char *handle = handles[i];
        UserInfo *u = &users[i];
        UserSummary *s = &summaries[i];
        if (strcmp(u->rank, "不存在") == 0) 
        {
            // 无效用户：合并所有列
            fprintf(fp,
                "<tr>\n"
                "<td colspan=\"7\">用户 %s 不存在</td>\n"
                "</tr>\n", handle);
        } else 
        {
            // 有效用户
            fprintf(fp,
                "<tr>\n"
                "<td><a href=\"%s_report.html\" style=\"color:%s\">%s</a></td>\n"
                "<td style=\"color:%s\">%d</td>\n"
                "<td>%s</td>\n"
                "<td>%d</td>\n"
                "<td>%d</td>\n"
                "<td>%d</td>\n"
                "<td>%d</td>\n"
                "</tr>\n",
                handle, get_color_by_rating(u->rating), handle,
                get_color_by_rating(u->rating), u->rating,
                u->rank,
                s->totalContests,
                s->maxRating,
                s->recent180Contests,
                s->recent180MaxRating);
        }
    }

    fprintf(fp, "</table></body></html>\n");
    fclose(fp);

    for (int i = 0; i < userCount; i++) free(userList[i]);
    free(userList);
}