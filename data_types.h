#ifndef DATA_TYPES_H
#define DATA_TYPES_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// 用户基本信息
typedef struct {
    char handle[64];
    char rank[32];
    char avatar[256];
    int rating;
    int maxRating;
    int registrationTime;
    int contribution;
    int friendCount;
} UserInfo;

// 比赛记录（Rating变化）
typedef struct {
    int contestId;
    char contestName[128];
    int rank;
    int oldRating;
    int newRating;
    int ratingUpdateTime;   // Unix 时间戳
} RatingChange;

// 单次提交记录
typedef struct {
    int contestId;
    char problemIndex[8];
    char problemName[64];
    int problemRating;       // 题目难度分（可能为0）
    int creationTime;        // 提交时间戳
    char verdict[16];        // "OK" 表示通过
} Submission;

// 比赛基本信息（来自 contest.list）
typedef struct {
    int id;
    char name[128];
    int startTimeSeconds;
    int durationSeconds;
} Contest;

// 用户参加某场比赛的详细情况（包含补题统计）
typedef struct {
    int contestId;
    char contestName[128];
    int startTime;
    int oldRating;
    int newRating;
    int rank;
    int solvedDuring;        // 比赛期间通过题数
    int solvedAfter;         // 赛后补题通过题数
    char **duringSolved;     // 比赛期间通过题目列表（字符串数组）
    char **afterSolved;      // 补题通过题目列表
} ContestParticipation;

// 题目难度分统计（用于直方图）
typedef struct {
    int rating;               // 难度分（例如 800, 1000, ...）
    int totalSolved;          // 全部通过题数
    int solvedLastYear;       // 最近一年
    int solvedLast180;        // 最近180天
    int solvedLastMonth;      // 最近30天
} ProblemRatingStats;

// 用户概要统计
typedef struct {
    int totalContests;
    int maxRating;
    int recent180Contests;
    int recent180MaxRating;
} UserSummary;

#endif