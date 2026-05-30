#include "utils.h"
#include <stdio.h>

const char* get_color_by_rating(int rating) {
    if (rating >= 2400) return "#FF0000";      // 红
    if (rating >= 2100) return "#FF8C00";      // 橙
    if (rating >= 1900) return "#AA00AA";      // 紫
    if (rating >= 1600) return "#0000FF";      // 蓝
    if (rating >= 1400) return "#03A89E";      // 青
    if (rating >= 1200) return "#008000";      // 绿
    return "#808080";                          // 灰
}

char* timestamp_to_date(time_t timestamp, char *buf, size_t bufsize) {
    struct tm *tm_info = localtime(&timestamp);
    strftime(buf, bufsize, "%Y-%m-%d", tm_info);
    return buf;
}

time_t get_current_timestamp(void) {
    return time(NULL);
}

int is_within_days(time_t timestamp, int days) {
    time_t now = get_current_timestamp();
    return (now - timestamp) <= days * 24 * 3600;
}