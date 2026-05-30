#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

char* http_get(const char *url);  // 返回动态分配的字符串，调用者 free

#endif