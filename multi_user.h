#ifndef MULTI_USER_H
#define MULTI_USER_H

#include "data_types.h"

// 读取用户列表文件（每行一个 handle），返回数组和个数
int read_user_list(const char *filename, char ***handles, int *count);

// 生成多用户索引页面（展示所有用户基本信息，链接到各自的报告）
void generate_index_page(const char *output_file, char **handles, int count,
                         UserInfo *users, UserSummary *summaries);

#endif