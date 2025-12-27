#ifndef SOCKET_H
#define SOCKET_H

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <pthread.h>
#include "db.h"

#define MAX_CLIENTS 100
#define BUF_SIZE 65536

// 客户端信息结构体
typedef struct {
    int sockfd;
    struct sockaddr_in addr;
    int user_id;
    int role;           // 0普通用户，1群主/管理员
    int is_websocket;   // 是否是WebSocket连接
    int handshake_done; // WebSocket握手是否完成
} Client;

// 全局客户端数组和锁
extern Client clients[MAX_CLIENTS];
extern pthread_mutex_t mutex;

// 初始化服务端socket
int init_server(int port);

// 接收客户端连接
void* acpclients(void* arg);

// 处理客户端信息
void* handle_client(void* arg);

// 广播信息给所有客户端
void broadcast(const char* msg, int fds);

// 根据用户id获取客户端socket
int get_client_sockfd(int user_id);

// WebSocket握手处理
int websocket_handshake(int sockfd, const char* request);

// WebSocket帧解码
int websocket_decode(const unsigned char* data, int len, char* out);

// WebSocket帧编码发送
void websocket_send(int sockfd, const char* msg);

// 发送消息（自动判断WebSocket或普通Socket）
void send_message(Client* client, const char* msg);

// 广播消息（WebSocket版本）
void broadcast_ws(const char* msg, int exclude_fd);

#endif