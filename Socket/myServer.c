#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#define PORT 9090
#define BUFFER_SIZE 1024


int main(){
    int server_fd,client_fd;
    struct sockaddr_in server_addr,client_addr;
    socklen_t client_len = sizeof(client_addr);
    char buffer[BUFFER_SIZE];
    char *Message = "Here is Server";

    //配置网络地址
    server_addr.sin_family = AF_INET;
    server_addr.sin_port   = htons(PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if((server_fd = socket(AF_INET,SOCK_STREAM,0)) < 0)
        printf("Socket Failed!");

    //配置端口复用
    int opt = 1;
    setsockopt(server_fd,SOL_SOCKET,SO_REUSEADDR,&opt,sizeof(opt));

    //绑定端口
    if(bind(server_fd,(struct sockaddr*)&server_addr,sizeof(server_addr)) < 0)
        printf("bind failed");
    //开启监听
    if(listen(server_fd,5) < 0)
        printf("listen failed");
    else
        printf("开启监听，监听端口 9090\n");     
    //循环接受客户端连接
    while (1)
    {   
        client_fd = accept(server_fd,(struct sockaddr*)&client_addr,&client_len);
        //发送欢迎消息
        send(client_fd,Message,strlen(Message),0);   
        //循环读客户端消息
        while (1)
        {
            memset(buffer, 0, BUFFER_SIZE);
            int valRecv = recv(client_fd,buffer,BUFFER_SIZE-1,0);
            if (valRecv > 0)
            {
                printf("客户端消息:%s\n",buffer);
            }
            else if (valRecv == 0)
            {
                break;
            }
            
        }
        close(client_fd);
    }
    close(server_fd);
    return 0;
}