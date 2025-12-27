#include "socket.h"
#include "db.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>

int server_running = 1;

void signal_handler(int sig) {
    printf("\nShutting down server...\n");
    server_running = 0;
}

int main() {
    // 设置信号处理
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // 初始化客户端数组
    for (int i = 0; i < MAX_CLIENTS; i++) {
        clients[i].sockfd = 0;
        clients[i].user_id = -1;
        clients[i].role = 0;
        clients[i].is_websocket = 0;
        clients[i].handshake_done = 0;
    }

    // 测试数据库连接
    MYSQL *db = init_db();
    if (db == NULL) {
        fprintf(stderr, "MySQL connection failed!\n");
        return -1;
    }
    printf("MySQL connected successfully!\n");
    close_db(db);

    // 初始化服务端socket
    int serfd = init_server(2500);
    if (serfd < 0) {
        return -1;
    }

    printf("========================================\n");
    printf("  Chat Server Started on Port 2500\n");
    printf("  WebSocket support enabled\n");
    printf("  Press Ctrl+C to stop\n");
    printf("========================================\n");

    // 创建线程接收客户端连接
    pthread_t tid;
    pthread_create(&tid, NULL, acpclients, &serfd);
    pthread_detach(tid);

    // 主循环
    while (server_running) {
        sleep(1);
    }

    close(serfd);
    printf("Server stopped.\n");
    return 0;
}
