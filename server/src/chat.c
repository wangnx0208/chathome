#include "chat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

extern Client* get_client_by_userid(int user_id);

// 检查是否是群成员
int is_group_member(MYSQL* db, int group_id, int user_id) {
    char sql[256];
    sprintf(sql, "SELECT id FROM group_members WHERE group_id=%d AND user_id=%d", group_id, user_id);
    MYSQL_RES* res = execute_query(db, sql);
    int is_member = (res && mysql_num_rows(res) > 0);
    if (res) mysql_free_result(res);
    return is_member;
}

// 检查是否是群主
int is_group_owner(MYSQL* db, int group_id, int user_id) {
    char sql[256];
    sprintf(sql, "SELECT id FROM chatgroups WHERE id=%d AND creater_id=%d", group_id, user_id);
    MYSQL_RES* res = execute_query(db, sql);
    int is_owner = (res && mysql_num_rows(res) > 0);
    if (res) mysql_free_result(res);
    return is_owner;
}

// 检查是否是群管理员
int is_group_admin(MYSQL* db, int group_id, int user_id) {
    char sql[256];
    sprintf(sql, "SELECT id FROM group_members WHERE group_id=%d AND user_id=%d AND is_admin=1", group_id, user_id);
    MYSQL_RES* res = execute_query(db, sql);
    int is_admin = (res && mysql_num_rows(res) > 0);
    if (res) mysql_free_result(res);
    return is_admin;
}

// 检查是否在群内被禁言
int is_muted_in_group(MYSQL* db, int group_id, int user_id) {
    char sql[256];
    sprintf(sql, "SELECT id FROM group_members WHERE group_id=%d AND user_id=%d AND is_muted=1", group_id, user_id);
    MYSQL_RES* res = execute_query(db, sql);
    int is_muted = (res && mysql_num_rows(res) > 0);
    if (res) mysql_free_result(res);
    return is_muted;
}

// 发送消息给群成员
void send_to_group_members(MYSQL* db, int group_id, const char* msg, int exclude_user_id) {
    char sql[256];
    sprintf(sql, "SELECT user_id FROM group_members WHERE group_id=%d", group_id);
    MYSQL_RES* res = execute_query(db, sql);
    if (res) {
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            int uid = atoi(row[0]);
            Client* c = get_client_by_userid(uid);
            if (c && c->sockfd > 0) {
                send_message(c, msg);
            }
        }
        mysql_free_result(res);
    }
}

// 消息分发
void handle_message(MYSQL* db, Client* client, const char* buf) {
    json_object* obj = json_tokener_parse(buf);
    if (!obj) {
        send_message(client, "{\"type\":\"error\",\"msg\":\"Invalid JSON\"}");
        return;
    }

    json_object* type_obj;
    if (!json_object_object_get_ex(obj, "type", &type_obj)) {
        send_message(client, "{\"type\":\"error\",\"msg\":\"No type\"}");
        json_object_put(obj);
        return;
    }

    const char* type = json_object_get_string(type_obj);
    
    if (strcmp(type, "register") == 0) handle_register(db, client, obj);
    else if (strcmp(type, "login") == 0) handle_login(db, client, obj);
    else if (strcmp(type, "chat") == 0) handle_chat(db, client, obj);
    else if (strcmp(type, "file") == 0) handle_file(db, client, obj);
    else if (strcmp(type, "changepwd") == 0) handle_changepwd(db, client, obj);
    else if (strcmp(type, "logout") == 0) handle_logout(db, client, obj);
    else if (strcmp(type, "online_users") == 0) handle_online_users(db, client, obj);
    else if (strcmp(type, "kick") == 0) handle_kick(db, client, obj);
    else if (strcmp(type, "mute") == 0) handle_mute(db, client, obj);
    else if (strcmp(type, "unmute") == 0) handle_unmute(db, client, obj);
    else if (strcmp(type, "group_list") == 0) handle_group_list(db, client, obj);
    else if (strcmp(type, "history") == 0) handle_history(db, client, obj);
    else if (strcmp(type, "create_group") == 0) handle_create_group(db, client, obj);
    else if (strcmp(type, "delete_group") == 0) handle_delete_group(db, client, obj);
    else if (strcmp(type, "join_group") == 0) handle_join_group(db, client, obj);
    else if (strcmp(type, "leave_group") == 0) handle_leave_group(db, client, obj);
    else if (strcmp(type, "group_members") == 0) handle_group_members(db, client, obj);
    else if (strcmp(type, "add_member") == 0) handle_add_member(db, client, obj);
    else if (strcmp(type, "remove_member") == 0) handle_remove_member(db, client, obj);
    else if (strcmp(type, "delete_account") == 0) handle_delete_account(db, client, obj);
    else if (strcmp(type, "set_admin") == 0) handle_set_admin(db, client, obj);
    else if (strcmp(type, "remove_admin") == 0) handle_remove_admin(db, client, obj);
    else send_message(client, "{\"type\":\"error\",\"msg\":\"unknown type\"}");
    
    json_object_put(obj);
}

// 注册
void handle_register(MYSQL* db, Client* client, json_object* obj) {
    const char* username = json_object_get_string(json_object_object_get(obj, "username"));
    const char* password = json_object_get_string(json_object_object_get(obj, "password"));
    const char* email = json_object_get_string(json_object_object_get(obj, "email"));

    int ret = user_register(db, username, password, email);
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("register"));
    json_object_object_add(res, "code", json_object_new_int(ret == 0 ? 0 : ret));
    json_object_object_add(res, "msg", json_object_new_string(
        ret == 0 ? "注册成功" : (ret == -1 ? "用户名已存在" : "注册失败")));
    
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}

// 登录
void handle_login(MYSQL* db, Client* client, json_object* obj) {
    const char* username = json_object_get_string(json_object_object_get(obj, "username"));
    const char* password = json_object_get_string(json_object_object_get(obj, "password"));

    int user_id = user_login(db, username, password);
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("login"));
    
    if (user_id > 0) {
        char sql[256];
        sprintf(sql, "SELECT role FROM users WHERE id=%d", user_id);
        MYSQL_RES* result = execute_query(db, sql);
        int role = 0;
        if (result && mysql_num_rows(result) > 0) {
            MYSQL_ROW row = mysql_fetch_row(result);
            role = atoi(row[0]);
            mysql_free_result(result);
        }
        
        client->user_id = user_id;
        client->role = role;
        
        json_object_object_add(res, "code", json_object_new_int(0));
        json_object_object_add(res, "msg", json_object_new_string("登录成功"));
        json_object_object_add(res, "user_id", json_object_new_int(user_id));
        json_object_object_add(res, "username", json_object_new_string(username));
        json_object_object_add(res, "role", json_object_new_int(role));
    } else {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("用户名或密码错误"));
    }
    
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}

// 修改密码
void handle_changepwd(MYSQL* db, Client* client, json_object* obj) {
    const char* username = json_object_get_string(json_object_object_get(obj, "username"));
    const char* email = json_object_get_string(json_object_object_get(obj, "email"));
    const char* new_password = json_object_get_string(json_object_object_get(obj, "new_password"));

    int ret = change_password(db, (char*)username, email, new_password);
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("changepwd"));
    json_object_object_add(res, "code", json_object_new_int(ret));
    json_object_object_add(res, "msg", json_object_new_string(
        ret == 0 ? "修改成功" : (ret == -1 ? "用户名或邮箱不匹配" : "修改失败")));
    
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}

// 退出
void handle_logout(MYSQL* db, Client* client, json_object* obj) {
    if (client->user_id > 0) {
        update_status(db, client->user_id, 0);
        client->user_id = -1;
        client->role = 0;
    }
    send_message(client, "{\"type\":\"logout\",\"code\":0}");
}

// 在线用户
void handle_online_users(MYSQL* db, Client* client, json_object* obj) {
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("online_users"));
    json_object* users = json_object_new_array();
    
    pthread_mutex_lock(&mutex);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].sockfd != 0 && clients[i].user_id > 0) {
            json_object* user = json_object_new_object();
            json_object_object_add(user, "user_id", json_object_new_int(clients[i].user_id));
            char* name = get_username(db, clients[i].user_id);
            json_object_object_add(user, "username", json_object_new_string(name));
            json_object_object_add(user, "role", json_object_new_int(clients[i].role));
            free(name);
            json_object_array_add(users, user);
        }
    }
    pthread_mutex_unlock(&mutex);
    
    json_object_object_add(res, "users", users);
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}

// 踢人
void handle_kick(MYSQL* db, Client* client, json_object* obj) {
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("kick"));
    
    if (client->role != 1) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("无权限"));
    } else {
        int target_id = json_object_get_int(json_object_object_get(obj, "target_id"));
        Client* target = get_client_by_userid(target_id);
        if (target) {
            send_message(target, "{\"type\":\"kicked\",\"msg\":\"你已被踢出\"}");
            close(target->sockfd);
            target->sockfd = 0;
            target->user_id = -1;
            json_object_object_add(res, "code", json_object_new_int(0));
            json_object_object_add(res, "msg", json_object_new_string("已踢出"));
        } else {
            json_object_object_add(res, "code", json_object_new_int(-2));
            json_object_object_add(res, "msg", json_object_new_string("用户不在线"));
        }
    }
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}

// 禁言（群内禁言）
void handle_mute(MYSQL* db, Client* client, json_object* obj) {
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("mute"));
    
    int target_id = json_object_get_int(json_object_object_get(obj, "target_id"));
    int group_id = json_object_get_int(json_object_object_get(obj, "group_id"));
    
    if (group_id <= 0) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("请在群内操作"));
        send_message(client, json_object_to_json_string(res));
        json_object_put(res);
        return;
    }
    
    // 检查权限：群主 或 群管理员
    int is_owner = is_group_owner(db, group_id, client->user_id);
    int is_admin = is_group_admin(db, group_id, client->user_id);
    
    if (!is_owner && !is_admin) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("无权限"));
    } else if (is_group_owner(db, group_id, target_id)) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("不能禁言群主"));
    } else if (is_admin && !is_owner && is_group_admin(db, group_id, target_id)) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("不能禁言其他管理员"));
    } else {
        char sql[256];
        sprintf(sql, "UPDATE group_members SET is_muted=1 WHERE group_id=%d AND user_id=%d", group_id, target_id);
        if (execute_sql(db, sql) == 0) {
            Client* target = get_client_by_userid(target_id);
            if (target) send_message(target, "{\"type\":\"muted\",\"msg\":\"你已被禁言\"}");
            json_object_object_add(res, "code", json_object_new_int(0));
            json_object_object_add(res, "msg", json_object_new_string("已禁言"));
        } else {
            json_object_object_add(res, "code", json_object_new_int(-2));
            json_object_object_add(res, "msg", json_object_new_string("禁言失败"));
        }
    }
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}

// 解禁（群内解禁）
void handle_unmute(MYSQL* db, Client* client, json_object* obj) {
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("unmute"));
    
    int target_id = json_object_get_int(json_object_object_get(obj, "target_id"));
    int group_id = json_object_get_int(json_object_object_get(obj, "group_id"));
    
    if (group_id <= 0) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("请在群内操作"));
        send_message(client, json_object_to_json_string(res));
        json_object_put(res);
        return;
    }
    
    // 检查权限：群主 或 群管理员
    int is_owner = is_group_owner(db, group_id, client->user_id);
    int is_admin = is_group_admin(db, group_id, client->user_id);
    
    if (!is_owner && !is_admin) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("无权限"));
    } else {
        char sql[256];
        sprintf(sql, "UPDATE group_members SET is_muted=0 WHERE group_id=%d AND user_id=%d", group_id, target_id);
        if (execute_sql(db, sql) == 0) {
            Client* target = get_client_by_userid(target_id);
            if (target) send_message(target, "{\"type\":\"unmuted\",\"msg\":\"已解除禁言\"}");
            json_object_object_add(res, "code", json_object_new_int(0));
            json_object_object_add(res, "msg", json_object_new_string("已解禁"));
        } else {
            json_object_object_add(res, "code", json_object_new_int(-2));
            json_object_object_add(res, "msg", json_object_new_string("解禁失败"));
        }
    }
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}

// 获取聊天历史记录
void handle_history(MYSQL* db, Client* client, json_object* obj) {
    int receiver_type = json_object_get_int(json_object_object_get(obj, "receiver_type"));
    int receiver_id = json_object_get_int(json_object_object_get(obj, "receiver_id"));
    
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("history"));
    json_object_object_add(res, "receiver_type", json_object_new_int(receiver_type));
    json_object_object_add(res, "receiver_id", json_object_new_int(receiver_id));
    json_object* messages = json_object_new_array();
    
    char sql[512];
    if (receiver_type == 0) {
        // 群聊历史 (receiver_type=0)
        if (!is_group_member(db, receiver_id, client->user_id)) {
            json_object_object_add(res, "messages", messages);
            send_message(client, json_object_to_json_string(res));
            json_object_put(res);
            return;
        }
        sprintf(sql, "SELECT c.sender_id, u.username, c.content, c.filepath, c.sendtime "
                     "FROM chat_records c JOIN users u ON c.sender_id=u.id "
                     "WHERE c.receiver_type=0 AND c.receiver_id=%d "
                     "ORDER BY c.sendtime DESC LIMIT 50", receiver_id);
    } else {
        // 私聊历史 (receiver_type=1)
        sprintf(sql, "SELECT c.sender_id, u.username, c.content, c.filepath, c.sendtime "
                     "FROM chat_records c JOIN users u ON c.sender_id=u.id "
                     "WHERE c.receiver_type=1 AND "
                     "((c.sender_id=%d AND c.receiver_id=%d) OR (c.sender_id=%d AND c.receiver_id=%d)) "
                     "ORDER BY c.sendtime DESC LIMIT 50", 
                     client->user_id, receiver_id, receiver_id, client->user_id);
    }
    
    MYSQL_RES* result = execute_query(db, sql);
    if (result) {
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(result))) {
            json_object* msg = json_object_new_object();
            json_object_object_add(msg, "sender_id", json_object_new_int(atoi(row[0])));
            json_object_object_add(msg, "sender_name", json_object_new_string(row[1]));
            json_object_object_add(msg, "content", json_object_new_string(row[2] ? row[2] : ""));
            if (row[3] && strlen(row[3]) > 0) {
                json_object_object_add(msg, "filepath", json_object_new_string(row[3]));
            }
            json_object_array_add(messages, msg);
        }
        mysql_free_result(result);
    }
    
    json_object_object_add(res, "messages", messages);
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}

// 获取用户加入的群列表
void handle_group_list(MYSQL* db, Client* client, json_object* obj) {
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("group_list"));
    json_object* groups = json_object_new_array();
    
    if (client->user_id > 0) {
        char sql[512];
        sprintf(sql, "SELECT g.id, g.name, g.creater_id, m.is_admin FROM chatgroups g "
                     "INNER JOIN group_members m ON g.id = m.group_id "
                     "WHERE m.user_id = %d", client->user_id);
        MYSQL_RES* result = execute_query(db, sql);
        if (result) {
            MYSQL_ROW row;
            while ((row = mysql_fetch_row(result))) {
                json_object* group = json_object_new_object();
                json_object_object_add(group, "id", json_object_new_int(atoi(row[0])));
                json_object_object_add(group, "name", json_object_new_string(row[1]));
                json_object_object_add(group, "owner_id", json_object_new_int(atoi(row[2])));
                json_object_object_add(group, "is_owner", json_object_new_boolean(atoi(row[2]) == client->user_id));
                json_object_object_add(group, "is_admin", json_object_new_boolean(row[3] ? atoi(row[3]) : 0));
                json_object_array_add(groups, group);
            }
            mysql_free_result(result);
        }
    }
    
    json_object_object_add(res, "groups", groups);
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}

// 创建群
void handle_create_group(MYSQL* db, Client* client, json_object* obj) {
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("create_group"));
    
    if (client->user_id <= 0) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("请先登录"));
        send_message(client, json_object_to_json_string(res));
        json_object_put(res);
        return;
    }
    
    const char* name = json_object_get_string(json_object_object_get(obj, "name"));
    if (!name || strlen(name) == 0) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("群名不能为空"));
        send_message(client, json_object_to_json_string(res));
        json_object_put(res);
        return;
    }
    
    char sql[512];
    sprintf(sql, "SELECT id FROM chatgroups WHERE name='%s'", name);
    MYSQL_RES* result = execute_query(db, sql);
    if (result && mysql_num_rows(result) > 0) {
        mysql_free_result(result);
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("群名已存在"));
        send_message(client, json_object_to_json_string(res));
        json_object_put(res);
        return;
    }
    if (result) mysql_free_result(result);
    
    sprintf(sql, "INSERT INTO chatgroups (name, creater_id) VALUES ('%s', %d)", name, client->user_id);
    if (execute_sql(db, sql) == 0) {
        int group_id = (int)mysql_insert_id(db);
        sprintf(sql, "INSERT INTO group_members (group_id, user_id) VALUES (%d, %d)", group_id, client->user_id);
        execute_sql(db, sql);
        json_object_object_add(res, "code", json_object_new_int(0));
        json_object_object_add(res, "msg", json_object_new_string("创建成功"));
        json_object_object_add(res, "group_id", json_object_new_int(group_id));
    } else {
        json_object_object_add(res, "code", json_object_new_int(-2));
        json_object_object_add(res, "msg", json_object_new_string("创建失败"));
    }
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}

// 删除群
void handle_delete_group(MYSQL* db, Client* client, json_object* obj) {
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("delete_group"));
    
    int group_id = json_object_get_int(json_object_object_get(obj, "group_id"));
    
    if (!is_group_owner(db, group_id, client->user_id) && client->role != 1) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("只有群主或管理员可以删除"));
    } else {
        char sql[256];
        sprintf(sql, "DELETE FROM chatgroups WHERE id=%d", group_id);
        if (execute_sql(db, sql) == 0) {
            json_object_object_add(res, "code", json_object_new_int(0));
            json_object_object_add(res, "msg", json_object_new_string("删除成功"));
        } else {
            json_object_object_add(res, "code", json_object_new_int(-2));
            json_object_object_add(res, "msg", json_object_new_string("删除失败"));
        }
    }
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}

// 加入群
void handle_join_group(MYSQL* db, Client* client, json_object* obj) {
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("join_group"));
    
    int group_id = json_object_get_int(json_object_object_get(obj, "group_id"));
    
    if (is_group_member(db, group_id, client->user_id)) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("已在群中"));
    } else {
        char sql[256];
        sprintf(sql, "INSERT INTO group_members (group_id, user_id) VALUES (%d, %d)", group_id, client->user_id);
        if (execute_sql(db, sql) == 0) {
            json_object_object_add(res, "code", json_object_new_int(0));
            json_object_object_add(res, "msg", json_object_new_string("加入成功"));
        } else {
            json_object_object_add(res, "code", json_object_new_int(-2));
            json_object_object_add(res, "msg", json_object_new_string("加入失败"));
        }
    }
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}

// 退出群
void handle_leave_group(MYSQL* db, Client* client, json_object* obj) {
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("leave_group"));
    
    int group_id = json_object_get_int(json_object_object_get(obj, "group_id"));
    
    if (is_group_owner(db, group_id, client->user_id)) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("群主不能退出，请先转让或删除群"));
    } else {
        char sql[256];
        sprintf(sql, "DELETE FROM group_members WHERE group_id=%d AND user_id=%d", group_id, client->user_id);
        execute_sql(db, sql);
        json_object_object_add(res, "code", json_object_new_int(0));
        json_object_object_add(res, "msg", json_object_new_string("已退出"));
    }
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}

// 获取群成员
void handle_group_members(MYSQL* db, Client* client, json_object* obj) {
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("group_members"));
    
    int group_id = json_object_get_int(json_object_object_get(obj, "group_id"));
    json_object* members = json_object_new_array();
    
    char sql[512];
    sprintf(sql, "SELECT u.id, u.username, g.creater_id, m.is_admin FROM users u "
                 "INNER JOIN group_members m ON u.id = m.user_id "
                 "INNER JOIN chatgroups g ON m.group_id = g.id "
                 "WHERE m.group_id = %d", group_id);
    MYSQL_RES* result = execute_query(db, sql);
    if (result) {
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(result))) {
            json_object* member = json_object_new_object();
            json_object_object_add(member, "user_id", json_object_new_int(atoi(row[0])));
            json_object_object_add(member, "username", json_object_new_string(row[1]));
            json_object_object_add(member, "is_owner", json_object_new_boolean(atoi(row[0]) == atoi(row[2])));
            json_object_object_add(member, "is_admin", json_object_new_boolean(row[3] ? atoi(row[3]) : 0));
            json_object_array_add(members, member);
        }
        mysql_free_result(result);
    }
    
    json_object_object_add(res, "group_id", json_object_new_int(group_id));
    json_object_object_add(res, "members", members);
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}

// 添加成员（群主操作）
void handle_add_member(MYSQL* db, Client* client, json_object* obj) {
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("add_member"));
    
    int group_id = json_object_get_int(json_object_object_get(obj, "group_id"));
    int target_id = json_object_get_int(json_object_object_get(obj, "user_id"));
    
    if (!is_group_owner(db, group_id, client->user_id) && client->role != 1) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("无权限"));
    } else if (is_group_member(db, group_id, target_id)) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("用户已在群中"));
    } else {
        char sql[256];
        sprintf(sql, "INSERT INTO group_members (group_id, user_id) VALUES (%d, %d)", group_id, target_id);
        if (execute_sql(db, sql) == 0) {
            json_object_object_add(res, "code", json_object_new_int(0));
            json_object_object_add(res, "msg", json_object_new_string("添加成功"));
        } else {
            json_object_object_add(res, "code", json_object_new_int(-2));
            json_object_object_add(res, "msg", json_object_new_string("添加失败"));
        }
    }
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}

// 移除成员（群主或群管理员操作）
void handle_remove_member(MYSQL* db, Client* client, json_object* obj) {
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("remove_member"));
    
    int group_id = json_object_get_int(json_object_object_get(obj, "group_id"));
    int target_id = json_object_get_int(json_object_object_get(obj, "user_id"));
    
    // 检查权限：系统管理员 或 群主 或 群管理员
    int is_owner = is_group_owner(db, group_id, client->user_id);
    int is_admin = is_group_admin(db, group_id, client->user_id);
    int has_permission = (client->role == 1) || is_owner || is_admin;
    
    if (!has_permission) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("无权限"));
    } else if (is_group_owner(db, group_id, target_id)) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("不能移除群主"));
    } else if (is_admin && !is_owner && is_group_admin(db, group_id, target_id)) {
        // 管理员不能移除其他管理员
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("不能移除其他管理员"));
    } else {
        char sql[256];
        sprintf(sql, "DELETE FROM group_members WHERE group_id=%d AND user_id=%d", group_id, target_id);
        execute_sql(db, sql);
        json_object_object_add(res, "code", json_object_new_int(0));
        json_object_object_add(res, "msg", json_object_new_string("已移除"));
    }
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}

// 聊天消息
void handle_chat(MYSQL* db, Client* client, json_object* obj) {
    if (client->user_id <= 0) {
        send_message(client, "{\"type\":\"error\",\"msg\":\"请先登录\"}");
        return;
    }
    
    int receiver_type = json_object_get_int(json_object_object_get(obj, "receiver_type"));
    int receiver_id = json_object_get_int(json_object_object_get(obj, "receiver_id"));
    const char* content = json_object_get_string(json_object_object_get(obj, "content"));
    
    // 群聊检查
    if (receiver_type == 0) {
        // 检查是否是群成员
        if (!is_group_member(db, receiver_id, client->user_id)) {
            send_message(client, "{\"type\":\"error\",\"msg\":\"你不是该群成员\"}");
            return;
        }
        // 检查群内禁言
        if (is_muted_in_group(db, receiver_id, client->user_id)) {
            send_message(client, "{\"type\":\"error\",\"msg\":\"你在该群已被禁言\"}");
            return;
        }
    }
    
    char* sender_name = get_username(db, client->user_id);
    
    // 存储消息
    char sql2[1024];
    sprintf(sql2, "INSERT INTO chat_records (sender_id, receiver_type, receiver_id, content) VALUES (%d, %d, %d, '%s')",
            client->user_id, receiver_type, receiver_id, content);
    execute_sql(db, sql2);
    
    // 构造消息
    json_object* msg = json_object_new_object();
    json_object_object_add(msg, "type", json_object_new_string("chat"));
    json_object_object_add(msg, "sender_id", json_object_new_int(client->user_id));
    json_object_object_add(msg, "sender_name", json_object_new_string(sender_name));
    json_object_object_add(msg, "receiver_type", json_object_new_int(receiver_type));
    json_object_object_add(msg, "receiver_id", json_object_new_int(receiver_id));
    json_object_object_add(msg, "content", json_object_new_string(content));
    const char* msg_str = json_object_to_json_string(msg);
    
    if (receiver_type == 0) {
        // 群聊：只发给群成员
        send_to_group_members(db, receiver_id, msg_str, -1);
    } else {
        // 私聊
        Client* target = get_client_by_userid(receiver_id);
        if (target) send_message(target, msg_str);
        send_message(client, msg_str);
    }
    
    free(sender_name);
    json_object_put(msg);
}

// 文件传输
void handle_file(MYSQL* db, Client* client, json_object* obj) {
    if (client->user_id <= 0) {
        send_message(client, "{\"type\":\"error\",\"msg\":\"请先登录\"}");
        return;
    }
    
    mkdir("files", 0777);
    
    int receiver_type = json_object_get_int(json_object_object_get(obj, "receiver_type"));
    int receiver_id = json_object_get_int(json_object_object_get(obj, "receiver_id"));
    const char* filename = json_object_get_string(json_object_object_get(obj, "filename"));
    const char* filedata = json_object_get_string(json_object_object_get(obj, "filedata"));
    
    // 群聊检查
    if (receiver_type == 0) {
        if (!is_group_member(db, receiver_id, client->user_id)) {
            send_message(client, "{\"type\":\"error\",\"msg\":\"你不是该群成员\"}");
            return;
        }
        if (is_muted_in_group(db, receiver_id, client->user_id)) {
            send_message(client, "{\"type\":\"error\",\"msg\":\"你在该群已被禁言\"}");
            return;
        }
    }
    
    char* sender_name = get_username(db, client->user_id);
    
    char filepath[256];
    sprintf(filepath, "files/%d_%s", client->user_id, filename);
    FILE* fp = fopen(filepath, "wb");
    if (!fp) {
        send_message(client, "{\"type\":\"error\",\"msg\":\"文件保存失败\"}");
        free(sender_name);
        return;
    }
    fwrite(filedata, 1, strlen(filedata), fp);
    fclose(fp);
    
    char sql[1024];
    sprintf(sql, "INSERT INTO chat_records (sender_id, receiver_type, receiver_id, content, filepath) VALUES (%d, %d, %d, '[文件]%s', '%s')",
            client->user_id, receiver_type, receiver_id, filename, filepath);
    execute_sql(db, sql);
    
    json_object* msg = json_object_new_object();
    json_object_object_add(msg, "type", json_object_new_string("file"));
    json_object_object_add(msg, "sender_id", json_object_new_int(client->user_id));
    json_object_object_add(msg, "sender_name", json_object_new_string(sender_name));
    json_object_object_add(msg, "filename", json_object_new_string(filename));
    json_object_object_add(msg, "filepath", json_object_new_string(filepath));
    json_object_object_add(msg, "receiver_type", json_object_new_int(receiver_type));
    json_object_object_add(msg, "receiver_id", json_object_new_int(receiver_id));
    const char* msg_str = json_object_to_json_string(msg);
    
    if (receiver_type == 0) {
        send_to_group_members(db, receiver_id, msg_str, -1);
    } else {
        Client* target = get_client_by_userid(receiver_id);
        if (target) send_message(target, msg_str);
        send_message(client, msg_str);
    }
    
    free(sender_name);
    json_object_put(msg);
}

// 注销账号
void handle_delete_account(MYSQL* db, Client* client, json_object* obj) {
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("delete_account"));
    
    if (client->user_id <= 0) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("请先登录"));
    } else {
        char sql[256];
        sprintf(sql, "DELETE FROM users WHERE id=%d", client->user_id);
        if (execute_sql(db, sql) == 0) {
            json_object_object_add(res, "code", json_object_new_int(0));
            json_object_object_add(res, "msg", json_object_new_string("账号已注销"));
            client->user_id = -1;
        } else {
            json_object_object_add(res, "code", json_object_new_int(-2));
            json_object_object_add(res, "msg", json_object_new_string("注销失败"));
        }
    }
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}

// 设置群管理员（仅群主可操作）
void handle_set_admin(MYSQL* db, Client* client, json_object* obj) {
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("set_admin"));
    
    int group_id = json_object_get_int(json_object_object_get(obj, "group_id"));
    int target_id = json_object_get_int(json_object_object_get(obj, "user_id"));
    
    if (!is_group_owner(db, group_id, client->user_id)) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("只有群主可以设置管理员"));
    } else if (target_id == client->user_id) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("群主不需要设置为管理员"));
    } else {
        char sql[256];
        sprintf(sql, "UPDATE group_members SET is_admin=1 WHERE group_id=%d AND user_id=%d", group_id, target_id);
        if (execute_sql(db, sql) == 0) {
            json_object_object_add(res, "code", json_object_new_int(0));
            json_object_object_add(res, "msg", json_object_new_string("已设为管理员"));
        } else {
            json_object_object_add(res, "code", json_object_new_int(-2));
            json_object_object_add(res, "msg", json_object_new_string("设置失败"));
        }
    }
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}

// 取消群管理员（仅群主可操作）
void handle_remove_admin(MYSQL* db, Client* client, json_object* obj) {
    json_object* res = json_object_new_object();
    json_object_object_add(res, "type", json_object_new_string("remove_admin"));
    
    int group_id = json_object_get_int(json_object_object_get(obj, "group_id"));
    int target_id = json_object_get_int(json_object_object_get(obj, "user_id"));
    
    if (!is_group_owner(db, group_id, client->user_id)) {
        json_object_object_add(res, "code", json_object_new_int(-1));
        json_object_object_add(res, "msg", json_object_new_string("只有群主可以取消管理员"));
    } else {
        char sql[256];
        sprintf(sql, "UPDATE group_members SET is_admin=0 WHERE group_id=%d AND user_id=%d", group_id, target_id);
        if (execute_sql(db, sql) == 0) {
            json_object_object_add(res, "code", json_object_new_int(0));
            json_object_object_add(res, "msg", json_object_new_string("已取消管理员"));
        } else {
            json_object_object_add(res, "code", json_object_new_int(-2));
            json_object_object_add(res, "msg", json_object_new_string("取消失败"));
        }
    }
    send_message(client, json_object_to_json_string(res));
    json_object_put(res);
}
