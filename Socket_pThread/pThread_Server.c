#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <pthread.h>

#define PORT 5050
#define BUFFER_SIZE 1024

// 线程处理函数
void *handle_client(void *arg){
    int client_fd = *(int *)arg;
    free(arg);  // 释放动态分配的内存
    char buffer[BUFFER_SIZE];
    char *welcome = "Welcome to Pthread Server!\n";

    send(client_fd, welcome, strlen(welcome), 0);

    while (1){
        memset(buffer, 0, BUFFER_SIZE);
        int valRecv = recv(client_fd, buffer, BUFFER_SIZE - 1, 0);

        if (valRecv > 0){
            printf("客户端消息: %s\n", buffer);
            send(client_fd, buffer, strlen(buffer), 0);  // 回声
        }
        else if (valRecv == 0){
            printf("客户端已断开\n");
            break;
        }
        else{
            perror("recv 错误");
            break;
        }
    }

    close(client_fd);
    return NULL;
}



int main(){
    int server_fd, client_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);

    // 配置服务器地址
    server_addr.sin_family = AF_INET;
    server_addr.sin_port   = htons(PORT);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    // 创建 socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0){
        perror("socket 创建失败");
        exit(EXIT_FAILURE);
    }

    // 端口复用
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // 绑定
    if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0){
        perror("bind 失败");
        exit(EXIT_FAILURE);
    }

    // 监听
    if (listen(server_fd, 5) < 0){
        perror("listen 失败");
        exit(EXIT_FAILURE);
    }

    printf("Pthread Server 启动，监听端口 %d...\n", PORT);

    while (1){
        client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
        if (client_fd < 0){
            perror("accept 失败");
            continue;
        }

        printf("新客户端连接: %s:%d\n",
               inet_ntoa(client_addr.sin_addr),
               ntohs(client_addr.sin_port));

        // 动态分配内存传递 client_fd 给线程
        int *pClietn = malloc(sizeof(int));
        pClietn = &client_fd;

        pthread_t pid;
        pthread_create(&pid,NULL,handle_client,pClietn);
        pthread_detach(pid);

    }

    close(server_fd);
    return 0;
}