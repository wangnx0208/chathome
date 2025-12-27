#ifndef DB_H
#define DB_H

#include <mysql/mysql.h>
#include <string.h>
#include <stdlib.h>
#include <string.h>

#define HOST "localhost"
#define USER "root"
#define PASSWORD "root"
#define DATABASE "chatroom"
#define PORT 3306

// 初始化数据库连接
MYSQL* init_db();

// 关闭数据库连接
void close_db(MYSQL* db);

// 执行f非查询SQL语句，insert,update,delete
int execute_sql(MYSQL* db, const char* sql);

// 执行查询结果
MYSQL_RES* execute_query(MYSQL* db, const char* sql);

#endif