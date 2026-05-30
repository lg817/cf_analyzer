#include "data_types.h"
#include "user_api.h"
#include "rating_api.h"
#include "submission_api.h"
#include "contest_api.h"
#include "analyzer.h"
#include "report_generator.h"
#include "multi_user.h"
#include "utils.h"
#include <curl/curl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#include <windows.h>
#define sleep(sec) Sleep((sec) * 1000)
#else
#include <unistd.h>
#endif

int is_user_in_list(const char *filename, const char *handle) 
{
    FILE *fp = fopen(filename, "r");
    if (!fp) return 0;
    char line[128];
    while (fgets(line, sizeof(line), fp)) 
    {
        line[strcspn(line, "\n")] = '\0';
        if (strcmp(line, handle) == 0) 
        {
            fclose(fp);
            return 1;
        }
    }
    fclose(fp);
    return 0;
}

void add_user_to_list(const char *filename, const char *handle) 
{
    if (is_user_in_list(filename, handle)) return;
    FILE *fp = fopen(filename, "a");
    if (!fp) 
    {
        fprintf(stderr, "Warning: Could not open %s for writing\n", filename);
        return;
    }
    fprintf(fp, "%s\n", handle);
    fclose(fp);
    printf("User '%s' added to %s\n", handle, filename);
}

void process_single_user_and_add(const char *handle, int add_to_list, const char *list_file) 
{
    UserInfo user;
    if (fetch_user_info(handle, &user) != 0) 
    {
        fprintf(stderr, "Failed to fetch user info for %s\n", handle);
        return;
    }
    printf("Processing %s (rating %d)...\n", user.handle, user.rating);

    RatingChange *history = NULL;
    int rc_count = fetch_rating_history(handle, &history);
    if (rc_count < 0) 
    {
        fprintf(stderr, "Failed to fetch rating history\n");
        return;
    }

    Submission *submissions = NULL;
    int sub_count = fetch_all_submissions(handle, &submissions);
    if (sub_count < 0) 
    {
        fprintf(stderr, "Failed to fetch submissions\n");
        free(history);
        return;
    }

    Contest *contests = NULL;
    int contest_cnt = fetch_contest_list(&contests);
    if (contest_cnt < 0) 
    {

        fprintf(stderr, "Failed to fetch contest list\n");
        free(history);
        free(submissions);
        return;
    }

    ContestParticipation *participations = NULL;
    int part_count = analyze_contest_participation(history, rc_count, submissions, sub_count, contests, contest_cnt, &participations);
    UserSummary summary;
    compute_user_summary(history, rc_count, &summary);

    ProblemRatingStats *prob_stats = NULL;
    int prob_count = analyze_problem_rating_stats(submissions, sub_count, &prob_stats);

    generate_html_report(handle, &user, history, rc_count, participations, part_count, prob_stats, prob_count, &summary);

    printf("Report generated: %s_report.html\n", handle);

    if (add_to_list)
    {
        add_user_to_list(list_file, handle);
    }

    free(history);
    free(submissions);
    free(contests);
    for (int i = 0; i < part_count; i++) 
    {
        for (int j = 0; j < participations[i].solvedDuring; j++) free(participations[i].duringSolved[j]);
        for (int j = 0; j < participations[i].solvedAfter; j++) free(participations[i].afterSolved[j]);
        free(participations[i].duringSolved);
        free(participations[i].afterSolved);
    }
    free(participations);
    free(prob_stats);
}

void interactive_mode(const char *list_file) 
{
    char input[128];
    printf("\n=== Codeforces Analyzer - Interactive Mode ===\n");
    printf("Enter Codeforces username (or 'quit' to exit): ");
    while (fgets(input, sizeof(input), stdin)) 
    {
        input[strcspn(input, "\n")] = '\0';
        if (strlen(input) == 0) continue;
        if (strcmp(input, "quit") == 0 || strcmp(input, "exit") == 0) 
        {
            printf("Exiting interactive mode.\n");
            break;
        }
        process_single_user_and_add(input, 1, list_file);
        printf("\nEnter another username (or 'quit' to exit): ");
    }
}

int main(int argc, char *argv[]) 
{
    curl_global_init(CURL_GLOBAL_DEFAULT);

    const char *user_list_file = "users.txt";

    if (argc == 1) 
    {
        // 交互模式
        FILE *clear = fopen(user_list_file, "w");
        if (clear) 
        {
            fclose(clear);
            printf("Users list cleared at start.\n");
        }
        interactive_mode(user_list_file);
    }
    else if (argc == 2) 
    {
        // 单用户模式：生成报告
        process_single_user_and_add(argv[1], 0, user_list_file);
    }
    else if (argc == 3 && strcmp(argv[1], "--multi") == 0) 
    {
        // 多用户模式
        char **handles = NULL;
        int user_count = 0;
        if (read_user_list(argv[2], &handles, &user_count) != 0 || user_count == 0) 
        {
            fprintf(stderr, "Failed to read user list or empty file.\n");
            curl_global_cleanup();
            return 1;
        }

        // 存储有效用户
        UserInfo *valid_users = NULL;
        UserSummary *valid_summaries = NULL;
        char **valid_handles = NULL;
        int valid_cnt = 0;

        // 存储无效用户
        char **invalid_handles = NULL;
        int invalid_cnt = 0;

        for (int i = 0; i < user_count; i++) 
        {
            const char *handle = handles[i];
            printf("[%d/%d] Processing %s...\n", i+1, user_count, handle);

            UserInfo tmp_user;
            if (fetch_user_info(handle, &tmp_user) != 0) 
            {
                // 用户不存在
                printf("  -> User does not exist.\n");
                invalid_cnt++;
                invalid_handles = realloc(invalid_handles, sizeof(char*) * invalid_cnt);
                invalid_handles[invalid_cnt-1] = strdup(handle);
                sleep(1);
                continue;
            }

            // 有效用户：生成完整报告
            printf("  -> Valid user, generating report.\n");
            process_single_user_and_add(handle, 0, "users.txt");

            // 获取统计信息用于表格
            RatingChange *history = NULL;
            int rc = fetch_rating_history(handle, &history);
            UserSummary sum;
            if (rc > 0) 
            {
                compute_user_summary(history, rc, &sum);
                free(history);
            } else 
            {
                memset(&sum, 0, sizeof(sum));
            }

            valid_cnt++;
            valid_handles = realloc(valid_handles, sizeof(char*) * valid_cnt);
            valid_users = realloc(valid_users, sizeof(UserInfo) * valid_cnt);
            valid_summaries = realloc(valid_summaries, sizeof(UserSummary) * valid_cnt);

            valid_handles[valid_cnt-1] = strdup(handle);
            valid_users[valid_cnt-1] = tmp_user;
            valid_summaries[valid_cnt-1] = sum;

            sleep(1);
        }

        // 构建最终总表数组,先有效后无效
        int total_cnt = valid_cnt + invalid_cnt;
        char **all_handles = malloc(sizeof(char*) * total_cnt);
        UserInfo *all_users = malloc(sizeof(UserInfo) * total_cnt);
        UserSummary *all_summaries = malloc(sizeof(UserSummary) * total_cnt);

        // 填充有效用户
        for (int i = 0; i < valid_cnt; i++) 
        {
            all_handles[i] = strdup(valid_handles[i]);
            all_users[i] = valid_users[i];
            all_summaries[i] = valid_summaries[i];
        }
        // 填充无效用户
        for (int i = 0; i < invalid_cnt; i++) 
        {
            int idx = valid_cnt + i;
            all_handles[idx] = strdup(invalid_handles[i]);
            strcpy(all_users[idx].handle, invalid_handles[i]);
            all_users[idx].rating = 0;
            strcpy(all_users[idx].rank, "不存在");
            all_users[idx].maxRating = 0;
            all_users[idx].contribution = 0;
            all_users[idx].friendCount = 0;
            all_users[idx].registrationTime = 0;
            all_users[idx].avatar[0] = '\0';
            memset(&all_summaries[idx], 0, sizeof(UserSummary));
        }

        // 生成索引页
        generate_index_page("index.html", all_handles, total_cnt, all_users, all_summaries);
        printf("Index page generated: index.html\n");

        for (int i = 0; i < valid_cnt; i++) free(valid_handles[i]);
        for (int i = 0; i < invalid_cnt; i++) free(invalid_handles[i]);
        for (int i = 0; i < total_cnt; i++) free(all_handles[i]);
        free(valid_handles);
        free(valid_users);
        free(valid_summaries);
        free(invalid_handles);
        free(all_handles);
        free(all_users);
        free(all_summaries);
        for (int i = 0; i < user_count; i++) free(handles[i]);
        free(handles);
    }
    else 
    {
        fprintf(stderr, "Usage:\n");
        fprintf(stderr, "  %s                     - interactive mode (add users to %s)\n", argv[0], user_list_file);
        fprintf(stderr, "  %s <handle>            - generate report for single user (not added to list)\n", argv[0]);
        fprintf(stderr, "  %s --multi <file>      - batch process users from file\n", argv[0]);
    }

    curl_global_cleanup();
    return 0;
}