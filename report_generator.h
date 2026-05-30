#ifndef REPORT_GENERATOR_H
#define REPORT_GENERATOR_H

#include "data_types.h"

void generate_html_report(const char *handle,
                          UserInfo *user,
                          RatingChange *history, int rc_count,
                          ContestParticipation *participations, int part_count,
                          ProblemRatingStats *prob_stats, int prob_count,
                          UserSummary *summary);
                          
void generate_error_page(const char *handle);
#endif