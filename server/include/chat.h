#ifndef CHAT_H
#define CHAT_H

#include "socket.h"
#include "user.h"
#include <json-c/json.h>

// 消息处理
void handle_message(MYSQL* db, Client* client, const char* buf);
void handle_login(MYSQL* db, Client* client, json_object* obj);
void handle_register(MYSQL* db, Client* client, json_object* obj);
void handle_chat(MYSQL* db, Client* client, json_object* obj);
void handle_file(MYSQL* db, Client* client, json_object* obj);
void handle_changepwd(MYSQL* db, Client* client, json_object* obj);
void handle_logout(MYSQL* db, Client* client, json_object* obj);

// 用户管理
void handle_online_users(MYSQL* db, Client* client, json_object* obj);
void handle_kick(MYSQL* db, Client* client, json_object* obj);
void handle_mute(MYSQL* db, Client* client, json_object* obj);
void handle_unmute(MYSQL* db, Client* client, json_object* obj);

// 群聊管理
void handle_group_list(MYSQL* db, Client* client, json_object* obj);
void handle_create_group(MYSQL* db, Client* client, json_object* obj);
void handle_delete_group(MYSQL* db, Client* client, json_object* obj);
void handle_join_group(MYSQL* db, Client* client, json_object* obj);
void handle_leave_group(MYSQL* db, Client* client, json_object* obj);
void handle_group_members(MYSQL* db, Client* client, json_object* obj);
void handle_add_member(MYSQL* db, Client* client, json_object* obj);
void handle_remove_member(MYSQL* db, Client* client, json_object* obj);
void handle_history(MYSQL* db, Client* client, json_object* obj);
void handle_delete_account(MYSQL* db, Client* client, json_object* obj);
void handle_set_admin(MYSQL* db, Client* client, json_object* obj);
void handle_remove_admin(MYSQL* db, Client* client, json_object* obj);

// 辅助函数
int is_group_member(MYSQL* db, int group_id, int user_id);
int is_group_owner(MYSQL* db, int group_id, int user_id);
void send_to_group_members(MYSQL* db, int group_id, const char* msg, int exclude_user_id);

#endif
