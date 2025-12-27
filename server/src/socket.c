#include "socket.h"
#include "chat.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <openssl/sha.h>

Client clients[MAX_CLIENTS];
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

// Base64编码表
static const char base64_table[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

// Base64编码
static void base64_encode(const unsigned char* input, int len, char* output) {
    int i, j;
    for (i = 0, j = 0; i < len; i += 3) {
        int val = (input[i] << 16) + (i + 1 < len ? input[i + 1] << 8 : 0) + (i + 2 < len ? input[i + 2] : 0);
        output[j++] = base64_table[(val >> 18) & 0x3F];
        output[j++] = base64_table[(val >> 12) & 0x3F];
        output[j++] = (i + 1 < len) ? base64_table[(val >> 6) & 0x3F] : '=';
        output[j++] = (i + 2 < len) ? base64_table[val & 0x3F] : '=';
    }
    output[j] = '\0';
}

// 初始化服务端socket
int init_server(int port) {
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("socket create failed");
        return -1;
    }

    int opt = 1;
    setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in seraddr;
    seraddr.sin_family = AF_INET;
    seraddr.sin_addr.s_addr = INADDR_ANY;
    seraddr.sin_port = htons(port);

    if (bind(sockfd, (struct sockaddr*)&seraddr, sizeof(seraddr)) < 0) {
        perror("bind failed");
        close(sockfd);
        return -1;
    }

    if (listen(sockfd, 10) < 0) {
        perror("listen failed");
        close(sockfd);
        return -1;
    }

    printf("Server listening on port %d\n", port);
    return sockfd;
}

// WebSocket握手处理
int websocket_handshake(int sockfd, const char* request) {
    // 查找Sec-WebSocket-Key
    const char* key_start = strstr(request, "Sec-WebSocket-Key: ");
    if (!key_start) return -1;
    
    key_start += 19;
    char key[128] = {0};
    int i = 0;
    while (key_start[i] != '\r' && key_start[i] != '\n' && i < 127) {
        key[i] = key_start[i];
        i++;
    }
    key[i] = '\0';

    // 拼接魔术字符串
    char concat[256];
    sprintf(concat, "%s258EAFA5-E914-47DA-95CA-C5AB0DC85B11", key);

    // SHA1哈希
    unsigned char sha1_result[SHA_DIGEST_LENGTH];
    SHA1((unsigned char*)concat, strlen(concat), sha1_result);

    // Base64编码
    char accept_key[64];
    base64_encode(sha1_result, SHA_DIGEST_LENGTH, accept_key);

    // 构造响应
    char response[512];
    sprintf(response,
        "HTTP/1.1 101 Switching Protocols\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Accept: %s\r\n\r\n",
        accept_key);

    send(sockfd, response, strlen(response), 0);
    return 0;
}

// WebSocket帧解码
int websocket_decode(const unsigned char* data, int len, char* out) {
    if (len < 2) return -1;

    int payload_len = data[1] & 0x7F;
    int mask_offset = 2;

    if (payload_len == 126) {
        payload_len = (data[2] << 8) | data[3];
        mask_offset = 4;
    } else if (payload_len == 127) {
        // 大数据包，简化处理
        return -1;
    }

    int masked = data[1] & 0x80;
    unsigned char mask[4] = {0};
    
    if (masked) {
        memcpy(mask, data + mask_offset, 4);
        mask_offset += 4;
    }

    for (int i = 0; i < payload_len && i < BUF_SIZE - 1; i++) {
        if (masked) {
            out[i] = data[mask_offset + i] ^ mask[i % 4];
        } else {
            out[i] = data[mask_offset + i];
        }
    }
    out[payload_len] = '\0';
    
    return payload_len;
}

// WebSocket帧编码发送
void websocket_send(int sockfd, const char* msg) {
    int len = strlen(msg);
    unsigned char frame[BUF_SIZE + 10];
    int frame_len = 0;

    frame[0] = 0x81; // FIN + Text frame
    
    if (len <= 125) {
        frame[1] = len;
        frame_len = 2;
    } else if (len <= 65535) {
        frame[1] = 126;
        frame[2] = (len >> 8) & 0xFF;
        frame[3] = len & 0xFF;
        frame_len = 4;
    } else {
        return; // 太大的消息不处理
    }

    memcpy(frame + frame_len, msg, len);
    send(sockfd, frame, frame_len + len, 0);
}

// 发送消息（自动判断WebSocket或普通Socket）
void send_message(Client* client, const char* msg) {
    if (client->is_websocket && client->handshake_done) {
        websocket_send(client->sockfd, msg);
    } else {
        send(client->sockfd, msg, strlen(msg), 0);
    }
}

// 广播消息（WebSocket版本）
void broadcast_ws(const char* msg, int exclude_fd) {
    pthread_mutex_lock(&mutex);
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].sockfd != 0 && clients[i].sockfd != exclude_fd) {
            send_message(&clients[i], msg);
        }
    }
    pthread_mutex_unlock(&mutex);
}

// 接收客户端连接
void* acpclients(void* arg) {
    int serfd = *(int*)arg;
    struct sockaddr_in cliaddr;
    socklen_t clilen = sizeof(cliaddr);

    while (1) {
        int clifd = accept(serfd, (struct sockaddr*)&cliaddr, &clilen);
        if (clifd < 0) {
            perror("accept failed");
            continue;
        }

        printf("New connection from %s:%d\n", 
               inet_ntoa(cliaddr.sin_addr), ntohs(cliaddr.sin_port));

        pthread_mutex_lock(&mutex);
        int i;
        for (i = 0; i < MAX_CLIENTS; i++) {
            if (clients[i].sockfd == 0) {
                clients[i].sockfd = clifd;
                clients[i].addr = cliaddr;
                clients[i].user_id = -1;
                clients[i].role = 0;
                clients[i].is_websocket = 0;
                clients[i].handshake_done = 0;
                break;
            }
        }
        pthread_mutex_unlock(&mutex);

        if (i >= MAX_CLIENTS) {
            const char* msg = "Server is full, try later\n";
            send(clifd, msg, strlen(msg), 0);
            close(clifd);
            continue;
        }

        pthread_t tid;
        pthread_create(&tid, NULL, handle_client, &clients[i]);
        pthread_detach(tid);
    }
    return NULL;
}

// 处理客户端信息
void* handle_client(void* arg) {
    Client* client = (Client*)arg;
    unsigned char buf[BUF_SIZE];
    char decoded[BUF_SIZE];
    MYSQL* db = init_db();

    while (1) {
        memset(buf, 0, BUF_SIZE);
        int n = recv(client->sockfd, buf, BUF_SIZE, 0);
        if (n <= 0) {
            printf("Client disconnected\n");
            break;
        }

        // 检查是否是WebSocket握手请求
        if (!client->handshake_done && strstr((char*)buf, "Upgrade: websocket")) {
            client->is_websocket = 1;
            if (websocket_handshake(client->sockfd, (char*)buf) == 0) {
                client->handshake_done = 1;
                printf("WebSocket handshake completed\n");
            }
            continue;
        }

        // 处理WebSocket帧
        if (client->is_websocket && client->handshake_done) {
            // 检查是否是关闭帧
            if ((buf[0] & 0x0F) == 0x08) {
                printf("WebSocket close frame received\n");
                break;
            }
            
            memset(decoded, 0, BUF_SIZE);
            int decoded_len = websocket_decode(buf, n, decoded);
            if (decoded_len > 0) {
                handle_message(db, client, decoded);
            }
        } else {
            // 普通TCP消息
            handle_message(db, client, (char*)buf);
        }
    }

    // 更新用户状态为离线
    if (client->user_id > 0) {
        update_status(db, client->user_id, 0);
    }

    // 清理客户端信息
    int fd = client->sockfd;
    pthread_mutex_lock(&mutex);
    client->sockfd = 0;
    client->user_id = -1;
    client->is_websocket = 0;
    client->handshake_done = 0;
    pthread_mutex_unlock(&mutex);
    
    close(fd);
    close_db(db);
    return NULL;
}

// 广播信息给所有客户端（兼容旧接口）
void broadcast(const char* msg, int fds) {
    broadcast_ws(msg, fds);
}

// 根据用户id获取客户端socket
int get_client_sockfd(int user_id) {
    pthread_mutex_lock(&mutex);
    int fd = -1;
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].user_id == user_id) {
            fd = clients[i].sockfd;
            break;
        }
    }
    pthread_mutex_unlock(&mutex);
    return fd;
}

// 根据用户id获取客户端指针
Client* get_client_by_userid(int user_id) {
    pthread_mutex_lock(&mutex);
    Client* c = NULL;
    for (int i = 0; i < MAX_CLIENTS; i++) {
        if (clients[i].user_id == user_id) {
            c = &clients[i];
            break;
        }
    }
    pthread_mutex_unlock(&mutex);
    return c;
}
