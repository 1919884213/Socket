#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PORT 3030
#define BUFFER_SIZE 1024

int main() {
    int sock_fd;
    struct sockaddr_in server_addr;
    char buffer[BUFFER_SIZE];
    char input[BUFFER_SIZE];

    // 1. 创建 socket
    if ((sock_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket 创建失败");
        exit(EXIT_FAILURE);
    }

    // 2. 配置服务器地址
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    if (inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr) <= 0) {
        perror("无效地址");
        close(sock_fd);
        exit(EXIT_FAILURE);
    }

    // 3. 连接服务器
    if (connect(sock_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("连接失败");
        close(sock_fd);
        exit(EXIT_FAILURE);
    }
    printf("已连接到服务器 127.0.0.1:%d\n", PORT);

    // 4. 接收欢迎消息
    memset(buffer, 0, BUFFER_SIZE);
    recv(sock_fd, buffer, BUFFER_SIZE - 1, 0);
    printf("服务器: %s\n", buffer);

    // 5. 主循环：发送消息并接收回声
    while (1) {
        printf("请输入消息 (输入 'quit' 退出): ");
        if (fgets(input, BUFFER_SIZE, stdin) == NULL)
            break;

        // 去掉末尾换行符
        input[strcspn(input, "\n")] = 0;

        if (strcmp(input, "quit") == 0) {
            printf("正在退出...\n");
            break;
        }

        // 发送消息
        if (send(sock_fd, input, strlen(input), 0) < 0) {
            perror("发送失败");
            break;
        }

        // 接收回声
        memset(buffer, 0, BUFFER_SIZE);
        int valRecv = recv(sock_fd, buffer, BUFFER_SIZE - 1, 0);
        if (valRecv > 0) {
            printf("服务器回声: %s\n\n", buffer);
        } else if (valRecv == 0) {
            printf("服务器已断开连接\n");
            break;
        } else {
            perror("接收失败");
            break;
        }
    }

    close(sock_fd);
    return 0;
}
