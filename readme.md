## 关键函数详解

### 一、多进程模型（`fork`）

| 函数 | 作用 | 关键点 |
|------|------|--------|
| `fork()` | 创建子进程 | 父进程返回子进程 PID，子进程返回 0，失败返回 -1 |
| `waitpid(pid, &status, options)` | 回收子进程 | `WNOHANG` 非阻塞；`-1` 等待任意子进程 |
| `signal(SIGCHLD, handler)` | 处理子进程退出信号 | 防止僵尸进程 |
| `close(fd)` | 关闭文件描述符 | 父子进程各自关闭不需要的 fd |

**典型流程：**
```c
while (1) {
    client_fd = accept(server_fd, ...);
    pid_t pid = fork();

    if (pid == 0) {          // 子进程
        close(server_fd);    // 关闭监听套接字
        handle_client(client_fd);
        exit(0);
    } else {                 // 父进程
        close(client_fd);    // 关闭已连接套接字
    }
}
```

**特点：** 每个子进程独立地址空间，互不影响，但开销大（拷贝页表、文件描述符表等）。

---

### 二、多线程模型（`pthread`）

| 函数 | 作用 | 关键点 |
|------|------|--------|
| `pthread_create(&tid, NULL, func, arg)` | 创建线程 | 传入 `void*` 参数，返回线程 ID |
| `pthread_detach(tid)` | 分离线程 | 线程结束后自动回收资源，无需 join |
| `pthread_join(tid, NULL)` | 等待线程结束 | 阻塞等待，类似 `waitpid` |
| `pthread_mutex_lock/unlock` | 互斥锁 | 保护共享资源（全局变量等） |

**典型流程：**
```c
while (1) {
    client_fd = accept(server_fd, ...);
    int *pclient = malloc(sizeof(int));
    *pclient = client_fd;

    pthread_t tid;
    pthread_create(&tid, NULL, handle_client, pclient);
    pthread_detach(tid);  // 自动回收
}
```

**注意：** `client_fd` 要通过 `malloc` 动态分配传给线程，避免主循环覆盖。

**特点：** 共享同一地址空间，创建开销小，但需注意线程安全和同步。

---

### 三、select IO 多路复用模型

| 函数 / 宏 | 作用 | 关键点 |
|-----------|------|--------|
| `select(maxfd+1, &rd, &wr, &ex, &tv)` | 监视多个 fd 的可读/可写/异常状态 | 阻塞直到有事件发生 |
| `FD_ZERO(fd_set*)` | 清空 fd 集合 | 每次调用 select 前必须重新设置 |
| `FD_SET(fd, fd_set*)` | 将 fd 加入集合 | 监听该 fd 的事件 |
| `FD_CLR(fd, fd_set*)` | 从集合移除 fd | — |
| `FD_ISSET(fd, fd_set*)` | 判断 fd 是否就绪 | 返回值非零表示就绪 |

**典型流程（单线程处理多客户端）：**
```c
fd_set readfds;
FD_ZERO(&readfds);
FD_SET(server_fd, &readfds);  // 加入监听套接字
int maxfd = server_fd;

while (1) {
    fd_set tmp = readfds;                       // 拷贝一份（select 会修改集合）
    int ret = select(maxfd + 1, &tmp, NULL, NULL, NULL);

    if (FD_ISSET(server_fd, &tmp)) {            // 新连接
        client_fd = accept(server_fd, ...);
        FD_SET(client_fd, &readfds);            // 加入监听
        if (client_fd > maxfd) maxfd = client_fd;
    }

    for (int i = 0; i <= maxfd; i++) {
        if (FD_ISSET(i, &tmp)) {                // 客户端有数据
            recv(i, ...);
            // ...
        }
    }
}
```

**特点：** 单线程/单进程同时处理多个连接，无需创建进程/线程。但受限于 `FD_SETSIZE`（默认 1024），且每次都要遍历所有 fd。

---

## 三种模型对比

| 模型 | 文件 | 核心函数 | 资源开销 | 并发上限 | 适用场景 |
|------|------|----------|----------|----------|----------|
| **多进程 fork** | `fork_Server.c` | `fork()`, `waitpid()` | 大（独立地址空间） | 一般（几十～几百） | 稳定性要求高 |
| **多线程 pthread** | `pThread_Server.c` | `pthread_create()`, `pthread_detach()` | 中（共享地址空间） | 较高（几百～几千） | 性能要求高 |
| **select IO复用** | （待实现） | `select()`, `FD_ISSET()` | 最小（单线程） | 有限（1024） | 连接数少，简单场景 |

---

## 相关命令速查

```bash
# 查看端口占用
netstat -tlnp | grep -E '3030|5050|9090'

# 查看进程
ps aux | grep -E 'Server|Client'

# 强制结束占用端口的进程
fuser -k 3030/tcp

# 后台运行多个客户端
for i in 1 2 3; do ./Socket/exe/myClient &; done
```
