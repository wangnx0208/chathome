#include "user.h"
#include <stdio.h>

// MD5加密
void md5(const char* input, char* output) {
    unsigned char result[MD5_DIGEST_LENGTH];
    MD5((unsigned char*)input, strlen(input), result);
    for (int i = 0; i < MD5_DIGEST_LENGTH; i++) {
        sprintf(output + (i * 2), "%02x", result[i]);
    }
    output[MD5_DIGEST_LENGTH * 2] = '\0';
}

// 用户注册：0成功，-1用户名已存在，-2失败
int user_register(MYSQL* db, const char* username, const char* password, const char* email) {
    char sql[512];
    sprintf(sql, "SELECT id FROM users WHERE username='%s'", username);
    MYSQL_RES* res = execute_query(db, sql);
    if (res != NULL && mysql_num_rows(res) > 0) {
        mysql_free_result(res);
        return -1;
    }
    mysql_free_result(res);
    char md5_password[33];
    md5(password, md5_password);
    sprintf(sql, "INSERT INTO users (username, password, email) VALUES ('%s', '%s', '%s')", username, md5_password, email);
    return execute_sql(db, sql) == 0 ? 0 : -2;
}

// 用户登录：返回用户ID, -1失败
int user_login(MYSQL* db, const char* username, const char* password) {
    char sql[512];
    sprintf(sql, "SELECT id, password FROM users WHERE username='%s'", username);
    MYSQL_RES* res = execute_query(db, sql);
    if (res == NULL || mysql_num_rows(res) == 0) {
        mysql_free_result(res);
        return -1;
    }
    
    MYSQL_ROW row = mysql_fetch_row(res);
    int user_id = atoi(row[0]);
    char stored_password[33];
    strcpy(stored_password, row[1]); 
    mysql_free_result(res);    

    char md5_password[33];
    md5(password, md5_password);
    if (strcmp(md5_password, stored_password) == 0) {
        update_status(db, user_id, 1);
        return  user_id;
    } else {
        return -1;
    }
}

// 修改密码:0成功，-1身份验证失败， -2失败
int change_password(MYSQL* db, char* username, const char* email, const char* new_password) {
    char sql[512];
    sprintf(sql, "SELECT id, password FROM users WHERE username='%s' AND email='%s'", username, email);
    MYSQL_RES* res = execute_query(db, sql);
    if (res == NULL || mysql_num_rows(res) == 0) {
        mysql_free_result(res);
        return -1;
    }
    mysql_free_result(res);
    char md5_password[33];
    md5(new_password, md5_password);

    sprintf(sql, "UPDATE users SET password='%s' WHERE username='%s'", md5_password, username);
    return execute_sql(db, sql) == 0 ? 0 : -2;
}

// 更新用户状态：0离线，1在线，2禁言
int update_status(MYSQL* db, int user_id, int status) {
    char sql[256];
    sprintf(sql, "UPDATE users SET status = %d WHERE id = %d", status, user_id);
    return execute_sql(db, sql);
}

// 获取用户名通过id
char* get_username(MYSQL* db, int user_id) {
    char sql[256];
    sprintf(sql, "SELECT username FROM users WHERE id = %d", user_id);
    MYSQL_RES* res = execute_query(db, sql);
    if (res == NULL || mysql_num_rows(res) == 0) {
        mysql_free_result(res);
        return "unknown";
    }

    MYSQL_ROW row = mysql_fetch_row(res);
    char* username = malloc(strlen(row[0]) + 1);
    strcpy(username, row[0]);
    mysql_free_result(res);
    return username;
}