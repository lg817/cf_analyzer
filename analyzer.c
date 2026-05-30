#include "analyzer.h"
#include "utils.h"
#include <string.h>

static Contest* find_contest_by_id(Contest *contests, int cnt, int contestId) 
{
    for (int i = 0; i < cnt; i++) 
    {
        if (contests[i].id == contestId)
            return &contests[i];
    }
    return NULL;
}

// 分析单场比赛的补题情况
static void analyze_one_contest(ContestParticipation *part,Submission *submissions, int sub_count,Contest *contest_info) 
{
    int start = contest_info->startTimeSeconds;
    int end = start + contest_info->durationSeconds;

    // 用链表记录题目通过状态
    struct ProblemNode {
        char key[32];
        int solved_during;
        int solved_after;
        struct ProblemNode *next;
    } *head = NULL;

    for (int i = 0; i < sub_count; i++) {
        Submission *s = &submissions[i];
        if (s->contestId != part->contestId) continue;
        if (strcmp(s->verdict, "OK") != 0) continue;

        char key[32];
        snprintf(key, sizeof(key), "%d_%s", s->contestId, s->problemIndex);
        struct ProblemNode *cur = head;
        while (cur) {
            if (strcmp(cur->key, key) == 0) break;
            cur = cur->next;
        }
        if (!cur) {
            cur = (struct ProblemNode*)malloc(sizeof(struct ProblemNode));
            strcpy(cur->key, key);
            cur->solved_during = 0;
            cur->solved_after = 0;
            cur->next = head;
            head = cur;
        }
        if (s->creationTime <= end) {
            cur->solved_during = 1;
        } else {
            if (!cur->solved_during)
                cur->solved_after = 1;
        }
    }

    // 统计并填充数组
    int count = 0;
    struct ProblemNode *p = head;
    while (p) { count++; p = p->next; }
    part->solvedDuring = 0;
    part->solvedAfter = 0;
    part->duringSolved = (char**)malloc(sizeof(char*) * count);
    part->afterSolved = (char**)malloc(sizeof(char*) * count);

    p = head;
    while (p) {
        if (p->solved_during) {
            part->duringSolved[part->solvedDuring++] = strdup(p->key);
        } else if (p->solved_after) {
            part->afterSolved[part->solvedAfter++] = strdup(p->key);
        }
        struct ProblemNode *next = p->next;
        free(p);
        p = next;
    }
}

int analyze_contest_participation(RatingChange *history, int rc_count,Submission *submissions, int sub_count,Contest *contests, int contest_cnt,ContestParticipation **participations) 
{
    if (rc_count == 0) return 0;
    *participations = (ContestParticipation*)malloc(sizeof(ContestParticipation) * rc_count);
    int valid = 0;
    for (int i = 0; i < rc_count; i++) {
        RatingChange *rc = &history[i];
        Contest *cinfo = find_contest_by_id(contests, contest_cnt, rc->contestId);
        if (!cinfo) continue;   // 比赛信息缺失，跳过
        ContestParticipation *p = &(*participations)[valid];
        p->contestId = rc->contestId;
        strcpy(p->contestName, rc->contestName);
        p->startTime = cinfo->startTimeSeconds;
        p->oldRating = rc->oldRating;
        p->newRating = rc->newRating;
        p->rank = rc->rank;
        analyze_one_contest(p, submissions, sub_count, cinfo);
        valid++;
    }
    if (valid < rc_count) {
        *participations = (ContestParticipation*)realloc(*participations, sizeof(ContestParticipation) * valid);
    }
    return valid;
}

void compute_user_summary(RatingChange *history, int rc_count, UserSummary *summary) 
{
    summary->totalContests = rc_count;
    summary->maxRating = 0;
    summary->recent180Contests = 0;
    summary->recent180MaxRating = 0;
    time_t now = get_current_timestamp();
    time_t limit = now - 180*24*3600;
    for (int i = 0; i < rc_count; i++) 
    {
        if (history[i].newRating > summary->maxRating)
            summary->maxRating = history[i].newRating;
        if (history[i].ratingUpdateTime >= limit) 
        {
            summary->recent180Contests++;
            if (history[i].newRating > summary->recent180MaxRating)
                summary->recent180MaxRating = history[i].newRating;
        }
    }
}

// 统计题目难度分分布
int analyze_problem_rating_stats(Submission *submissions, int sub_count, ProblemRatingStats **stats) 
{
    printf("Total submissions: %d\n", sub_count);
    int ok_count = 0;
    for (int i = 0; i < sub_count; i++) 
    {
        if (strcmp(submissions[i].verdict, "OK") == 0) ok_count++;
    }
    printf("OK submissions: %d\n", ok_count);
    // 使用哈希表（简单链表）记录每道题第一次 AC 的时间
    struct ProblemAC 
    {
        char key[64];
        int rating;
        time_t firstAC;
        struct ProblemAC *next;
    } *head = NULL;

    for (int i = 0; i < sub_count; i++) 
    {
        Submission *s = &submissions[i];
        if (strcmp(s->verdict, "OK") != 0) continue;
        char key[64];
        snprintf(key, sizeof(key), "%d_%s", s->contestId, s->problemIndex);
        struct ProblemAC *cur = head;
        while (cur) 
        {
            if (strcmp(cur->key, key) == 0) break;
            cur = cur->next;
        }
        if (!cur) 
        {
            cur = (struct ProblemAC*)malloc(sizeof(struct ProblemAC));
            strcpy(cur->key, key);
            cur->rating = s->problemRating;
            cur->firstAC = s->creationTime;
            cur->next = head;
            head = cur;
        } else 
        {
            if (s->creationTime < cur->firstAC) 
            {
                cur->firstAC = s->creationTime;
                if (cur->rating == 0 && s->problemRating > 0)
                    cur->rating = s->problemRating;
            }
        }
    }

    // 按 rating 分组统计
    struct RatingGroup 
    {
        int rating;
        int total;
        int lastYear;
        int last180;
        int lastMonth;
        struct RatingGroup *next;
    } *groups = NULL;

    time_t now = get_current_timestamp();
    time_t yearAgo = now - 365*24*3600;
    time_t days180 = now - 180*24*3600;
    time_t monthAgo = now - 30*24*3600;

    struct ProblemAC *p = head;
    while (p) 
    {
        int r = p->rating;
        if (r == 0) r = 800;   // 未标注难度分的默认归为800
        struct RatingGroup *g = groups;
        while (g) 
        {
            if (g->rating == r) break;
            g = g->next;
        }
        if (!g) 
        {
            g = (struct RatingGroup*)malloc(sizeof(struct RatingGroup));
            g->rating = r;
            g->total = 0;
            g->lastYear = 0;
            g->last180 = 0;
            g->lastMonth = 0;
            g->next = groups;
            groups = g;
        }
        g->total++;
        if (p->firstAC >= yearAgo) g->lastYear++;
        if (p->firstAC >= days180) g->last180++;
        if (p->firstAC >= monthAgo) g->lastMonth++;
        p = p->next;
    }

    // 转换为有序数组并释放链表
    int cnt = 0;
    struct RatingGroup *g = groups;
    while (g) 
    {
        cnt++; 
        g = g->next; 
    }
    *stats = (ProblemRatingStats*)malloc(sizeof(ProblemRatingStats) * cnt);
    for (int i = 0; i < cnt; i++) 
    {
        // 每次找到最小的 rating
        struct RatingGroup *minPrev = NULL, *min = groups;
        struct RatingGroup *prev = NULL, *cur = groups;
        while (cur) 
        {
            if (cur->rating < min->rating) 
            {
                min = cur;
                minPrev = prev;
            }
            prev = cur;
            cur = cur->next;
        }
        if (minPrev) minPrev->next = min->next;
        else groups = min->next;
        (*stats)[i].rating = min->rating;
        (*stats)[i].totalSolved = min->total;
        (*stats)[i].solvedLastYear = min->lastYear;
        (*stats)[i].solvedLast180 = min->last180;
        (*stats)[i].solvedLastMonth = min->lastMonth;
        free(min);
    }

    // 释放链表 head
    while (head) 
    {
        struct ProblemAC *tmp = head;
        head = head->next;
        free(tmp);
    }
    printf("analyze_problem_rating_stats: about to return, cnt=%d\n", cnt);
    return cnt;
}