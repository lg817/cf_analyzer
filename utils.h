#ifndef UTILS_H
#define UTILS_H

#include <time.h>

const char* get_color_by_rating(int rating);
char* timestamp_to_date(time_t timestamp, char *buf, size_t bufsize);
time_t get_current_timestamp(void);
int is_within_days(time_t timestamp, int days);

#endif