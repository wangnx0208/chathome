#include "db.h"
#include <stdio.h>

// 初始化数据库连接
MYSQL* init_db() {
    MYSQL* db = mysql_init(NULL);
    if (db == NULL) {
        fprintf(stderr, "%s\n", mysql_error(db));
        return NULL;
    }

    if (!mysql_real_connect(db, HOST, USER, PASSWORD, DATABASE, PORT, NULL, 0)) {
        fprintf(stderr, "%s\n", mysql_error(db));
        mysql_close(db);
        return NULL;
    }

    mysql_set_character_set(db, "utf8");
    return db;
}

// 关闭数据库连接
void close_db(MYSQL* db) {
    if (db != NULL) {
        mysql_close(db);
    }
}

// 执行SQL语句
int execute_sql(MYSQL* db, const char* sql) {
    if (mysql_query(db, sql)) {
        fprintf(stderr, "%s\n", mysql_error(db));
        return -1;
    }
    return 0;
}

// 执行查询结果
MYSQL_RES* execute_query(MYSQL* db, const char* sql) {
    if (mysql_query(db, sql)) {
        fprintf(stderr, "%s\n", mysql_error(db));
        return NULL;
    }
    return mysql_store_result(db);
}
