#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

#define PORT 3030
#define BUFFER_SIZE 1024

void handle_client(int client_fd){
    char buffer[BUFFER_SIZE];
    char *welcome = "Welcome to Fork Server!\n";

    // 发送欢迎消息
    send(client_fd, welcome, strlen(welcome), 0);

    while (1){
        memset(buffer, 0, BUFFER_SIZE);
        int valRecv = recv(client_fd, buffer, BUFFER_SIZE - 1, 0);

        if (valRecv > 0){
            printf("客户端[%d]: %s\n", client_fd, buffer);

            // 回声服务：将消息返回给客户端
            send(client_fd, buffer, strlen(buffer), 0);
        }
        else if (valRecv == 0){
            printf("客户端[%d] 已断开\n", client_fd);
            break;
        }
        else{
            perror("recv 错误");
            break;
        }
    }

    close(client_fd);
    exit(0);
}



int main(){
    int server_fd, client_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    int opt = 1;

    // 创建 socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0){
        perror("socket 创建失败");
        exit(EXIT_FAILURE);
    }

    // 设置端口复用
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0){
        perror("setsockopt 失败");
        exit(EXIT_FAILURE);
    }

    // 配置服务器地址
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    // 绑定端口
    if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0){
        perror("bind 失败");
        exit(EXIT_FAILURE);
    }

    // 开始监听
    if (listen(server_fd, 5) < 0){
        perror("listen 失败");
        exit(EXIT_FAILURE);
    }

    printf("Fork Server 启动，监听端口 %d...\n", PORT);

    while (1){
        client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
        if (client_fd < 0){
            perror("accept 失败");
            continue;
        }

        printf("新客户端连接: %s:%d\n",
               inet_ntoa(client_addr.sin_addr),
               ntohs(client_addr.sin_port));

        pid_t pid = fork();
        if (pid == 0){
            // 子进程：处理客户端通信
            close(server_fd);
            handle_client(client_fd);
        }
        else if (pid > 0){
            // 父进程：关闭客户端 fd，继续接受新连接
            close(client_fd);
        }
        else{
            perror("fork 失败");
            close(client_fd);
        }
    }

    close(server_fd);
    return 0;
}