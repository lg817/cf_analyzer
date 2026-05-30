#ifndef ANALYZER_H
#define ANALYZER_H

#include "data_types.h"

// 分析用户参赛情况（补题）
int analyze_contest_participation(RatingChange *history, int rc_count,
                                  Submission *submissions, int sub_count,
                                  Contest *contests, int contest_cnt,
                                  ContestParticipation **participations);

// 计算用户概要统计
void compute_user_summary(RatingChange *history, int rc_count, UserSummary *summary);

// 分析题目难度分统计（全部、最近一年、180天、30天）
int analyze_problem_rating_stats(Submission *submissions, int sub_count,
                                 ProblemRatingStats **stats);

#endif