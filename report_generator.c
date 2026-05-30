#include "report_generator.h"
#include "utils.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

void generate_html_report(const char *handle, UserInfo *user,RatingChange *history, int rc_count,ContestParticipation *participations, int part_count, ProblemRatingStats *prob_stats, int prob_count,UserSummary *summary) 
{
    // 读取 users.txt 构建用户列表
    char **userList = NULL;
    int userCount = 0;
    FILE *uf = fopen("users.txt", "r");
    if (uf) {
        char line[128];
        while (fgets(line, sizeof(line), uf)) {
            line[strcspn(line, "\n")] = '\0';
            if (strlen(line) == 0) continue;
            userCount++;
            userList = (char**)realloc(userList, sizeof(char*) * userCount);
            userList[userCount-1] = strdup(line);
        }
        fclose(uf);
    }

    char filename[256];
    snprintf(filename, sizeof(filename), "%s_report.html", handle);
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        perror("Cannot open report file");
        for (int i = 0; i < userCount; i++) free(userList[i]);
        free(userList);
        return;
    }

    char date_buf[32];
    timestamp_to_date(user->registrationTime, date_buf, sizeof(date_buf));

    // 输出 HTML 头部
    fprintf(fp,
        "<!DOCTYPE html>\n"
        "<html>\n<head>\n"
        "<meta charset=\"UTF-8\">\n"
        "<title>Codeforces Report - %s</title>\n"
        "<script src=\"https://cdn.jsdelivr.net/npm/echarts@5.5.0/dist/echarts.min.js\"></script>\n"
        "<style>\n"
        "body { font-family: 'Segoe UI', Arial, sans-serif; margin: 20px; background: #f0f2f5; }\n"
        ".container { max-width: 1300px; margin: auto; background: white; padding: 25px; border-radius: 12px; box-shadow: 0 4px 12px rgba(0,0,0,0.1); }\n"
        ".search-box { margin-bottom: 20px; padding: 10px; background: #f8f9fa; border-radius: 8px; display: flex; gap: 10px; align-items: center; }\n"
        ".search-box input { flex: 1; padding: 8px; font-size: 16px; border: 1px solid #ccc; border-radius: 4px; }\n"
        ".search-box button { padding: 8px 16px; background: #007bff; color: white; border: none; border-radius: 4px; cursor: pointer; }\n"
        ".search-box button:hover { background: #0056b3; }\n"
        ".profile { display: flex; align-items: center; gap: 25px; margin-bottom: 30px; border-bottom: 2px solid #eee; padding-bottom: 20px; }\n"
        ".avatar img { width: 100px; border-radius: 50%%; border: 3px solid #ddd; }\n"
        ".rating { font-size: 36px; font-weight: bold; }\n"
        ".stats { display: grid; grid-template-columns: repeat(4,1fr); gap: 20px; margin-bottom: 40px; }\n"
        ".stat-card { background: #f8f9fa; padding: 15px; border-radius: 10px; text-align: center; box-shadow: 0 1px 3px rgba(0,0,0,0.1); }\n"
        ".stat-value { font-size: 32px; font-weight: bold; color: #2c3e50; }\n"
        "table { width: 100%%; border-collapse: collapse; margin-top: 20px; font-size: 14px; }\n"
        "th, td { border: 1px solid #dee2e6; padding: 10px; text-align: left; }\n"
        "th { background-color: #e9ecef; font-weight: 600; }\n"
        "tr:nth-child(even) { background-color: #f8f9fa; }\n"
        ".chart-container { margin: 40px 0; height: 450px; }\n"
        "footer { text-align: center; margin-top: 40px; color: #6c757d; font-size: 12px; }\n"
        "h2 { color: #343a40; border-left: 5px solid #007bff; padding-left: 15px; margin-top: 30px; }\n"
        "</style>\n"
        "</head>\n<body>\n<div class=\"container\">\n",
        handle
    );

    
    // 用户信息卡片
    fprintf(fp,
        "<div class=\"profile\">\n"
        "<div class=\"avatar\"><img src=\"%s\" alt=\"avatar\" onerror=\"this.src='https://codeforces.org/s/0/images/default-avatar.jpg'\"></div>\n"
        "<div>\n"
        "<h1 style=\"color:%s\">%s</h1>\n"
        "<div class=\"rating\" style=\"color:%s\">%d</div>\n"
        "<div>头衔: %s | 最高: %d | 注册: %s | 贡献: %d | 好友: %d</div>\n"
        "</div></div>\n",
        user->avatar,
        get_color_by_rating(user->rating), user->handle,
        get_color_by_rating(user->rating), user->rating,
        user->rank, user->maxRating, date_buf, user->contribution, user->friendCount
    );

    // 统计卡片
    fprintf(fp,
        "<div class=\"stats\">\n"
        "<div class=\"stat-card\"><div class=\"stat-value\">%d</div><div>比赛总数</div></div>\n"
        "<div class=\"stat-card\"><div class=\"stat-value\">%d</div><div>最高等级分</div></div>\n"
        "<div class=\"stat-card\"><div class=\"stat-value\">%d</div><div>近180天参赛</div></div>\n"
        "<div class=\"stat-card\"><div class=\"stat-value\">%d</div><div>近180天最高分</div></div>\n"
        "</div>\n",
        summary->totalContests, summary->maxRating,
        summary->recent180Contests, summary->recent180MaxRating
    );

    
    // 直方图
    if (prob_count > 0) {
        fprintf(fp, "<div class=\"chart-container\" id=\"problemChart\"></div>\n");
        fprintf(fp, "<script>\n");
        fprintf(fp, "var probRatings = [");
        for (int i = 0; i < prob_count; i++) {
            fprintf(fp, "%d%s", prob_stats[i].rating, (i==prob_count-1)?"":",");
        }
        fprintf(fp, "];\n");
        fprintf(fp, "var totalData = [");
        for (int i = 0; i < prob_count; i++) {
            int val = prob_stats[i].totalSolved;
            if (val < 0) val = 0;
            fprintf(fp, "%d%s", val, (i==prob_count-1)?"":",");
        }
        fprintf(fp, "];\n");
        fprintf(fp, "var yearData = [");
        for (int i = 0; i < prob_count; i++) {
            int val = prob_stats[i].solvedLastYear;
            if (val < 0) val = 0;
            fprintf(fp, "%d%s", val, (i==prob_count-1)?"":",");
        }
        fprintf(fp, "];\n");
        fprintf(fp, "var days180Data = [");
        for (int i = 0; i < prob_count; i++) {
            int val = prob_stats[i].solvedLast180;
            if (val < 0) val = 0;
            fprintf(fp, "%d%s", val, (i==prob_count-1)?"":",");
        }
        fprintf(fp, "];\n");
        fprintf(fp, "var monthData = [");
        for (int i = 0; i < prob_count; i++) {
            int val = prob_stats[i].solvedLastMonth;
            if (val < 0) val = 0;
            fprintf(fp, "%d%s", val, (i==prob_count-1)?"":",");
        }
        fprintf(fp, "];\n");
        fprintf(fp,
            "var problemChart = echarts.init(document.getElementById('problemChart'));\n"
            "problemChart.setOption({\n"
            "    title: { text: '解题数量按题目难度分布', left: 'center' },\n"
            "    tooltip: { trigger: 'axis' },\n"
            "    legend: { data: ['全部', '最近一年', '最近180天', '最近30天'], top: 30 },\n"
            "    xAxis: { type: 'category', data: probRatings, name: '题目难度分', axisLabel: { show: false } },\n"
            "    yAxis: { type: 'value', name: '通过题数' },\n"
            "    series: [\n"
            "        { name: '全部', type: 'bar', data: totalData },\n"
            "        { name: '最近一年', type: 'bar', data: yearData },\n"
            "        { name: '最近180天', type: 'bar', data: days180Data },\n"
            "        { name: '最近30天', type: 'bar', data: monthData }\n"
            "    ]\n"
            "});\n"
        );
        fprintf(fp, "</script>\n");
    }

    // 比赛详情表格
    fprintf(fp, "<h2>比赛详情（按时间由近到远）</h2>\n");
    fprintf(fp, "<table>\n<tr><th>比赛名称</th><th>时间</th><th>赛前Rating</th><th>赛后Rating</th><th>排名</th><th>赛中AC</th><th>补题AC</th></tr>\n");
    for (int i = part_count-1; i >= 0; i--) {
        ContestParticipation *p = &participations[i];
        char timebuf[32];
        timestamp_to_date(p->startTime, timebuf, sizeof(timebuf));
        fprintf(fp, "<tr>");
        fprintf(fp, "<td>%s</td><td>%s</td>", p->contestName, timebuf);
        fprintf(fp, "<td style=\"color:%s\">%d</td>", get_color_by_rating(p->oldRating), p->oldRating);
        fprintf(fp, "<td style=\"color:%s\">%d</td>", get_color_by_rating(p->newRating), p->newRating);
        fprintf(fp, "<td>%d</td><td>%d</td><td>%d</td>", p->rank, p->solvedDuring, p->solvedAfter);
        fprintf(fp, "</tr>\n");
    }
    fprintf(fp, "</table>\n");

    // 补题详情
    fprintf(fp, "<h2>补题详情</h2>\n");
    int any_after = 0;
    for (int i = part_count-1; i >= 0; i--) {
        ContestParticipation *p = &participations[i];
        if (p->solvedAfter > 0) {
            any_after = 1;
            fprintf(fp, "<h3>%s</h3><ul>", p->contestName);
            for (int j = 0; j < p->solvedAfter; j++) {
                fprintf(fp, "<li>%s</li>", p->afterSolved[j]);
            }
            fprintf(fp, "</ul>\n");
        }
    }
    if (!any_after) fprintf(fp, "<p>暂未发现补题记录。</p>\n");

    fprintf(fp, "<footer>Generated by Codeforces Analyzer | Data from Codeforces API</footer>\n");
    fprintf(fp, "</div></body></html>\n");
    fclose(fp);

    // 释放 userList
    for (int i = 0; i < userCount; i++) free(userList[i]);
    free(userList);
}