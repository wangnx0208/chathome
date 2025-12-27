#ifndef USER_H
#define USER_H

#include "db.h"
#include <string.h>
#include <openssl/md5.h>

//MD5加密
void md5(const char* input, char* output);

// 用户注册：0成功，-1用户名已存在，-2失败
int user_register(MYSQL* db, const char* username, const char* password, const char* email);

// 用户登录：返回用户ID, -1失败
int user_login(MYSQL* db, const char* username, const char* password);

// 修改密码:0成功，-1身份验证失败， -2失败
int change_password(MYSQL* db, char* username, const char* email, const char* new_password);

// 更新用户状态：0离线，1在线，2禁言
int update_status(MYSQL* db, int user_id, int status);

// 获取用户名通过id
char* get_username(MYSQL* db, int user_id);

#endif