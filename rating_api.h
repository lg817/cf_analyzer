#ifndef RATING_API_H
#define RATING_API_H

#include "data_types.h"

int fetch_rating_history(const char *handle, RatingChange **history); // 返回数量，失败-1

#endif