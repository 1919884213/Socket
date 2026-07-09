#include <sys/socket.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <string.h>



#define PORT 3030
#define BUFFER_SIZE 1024



int main(){
    int server_fd;
    struct sockaddr_in server_addr;
    //配置服务器网络结构
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = ntohs(PORT);
    inet_pton(AF_INET,"127.0.0.1",&server_addr.sin_addr);
    char buffer[BUFFER_SIZE];
    //创建socket
    server_fd = socket(AF_INET,SOCK_STREAM,0);
    //连接服务器
    if(connect(server_fd,(struct sockaddr*)&server_addr,sizeof(server_addr)) < 0)
        printf("connect failed!");
    //接收服务器欢迎消息
    int valRecv = recv(server_fd,buffer,BUFFER_SIZE-1,0);
    if(valRecv > 0)
        printf("%s\n",buffer);        
    //循环写    
    while(1){
        memset(buffer, 0, BUFFER_SIZE); 
        fgets(buffer, BUFFER_SIZE, stdin);
        
        // 去掉换行符
        buffer[strcspn(buffer, "\n")] = '\0';
        
        // 输入 break 则断开连接
        if (strcmp(buffer, "break") == 0) {
            printf("正在断开连接...\n");
            break;
        }
        
        send(server_fd, buffer, strlen(buffer), 0);
    }

    close(server_fd);
    printf("已断开连接\n");
    return 0;
}