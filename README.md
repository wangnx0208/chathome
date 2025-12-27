# WebSocket 聊天室系统

基于C语言和WebSocket协议的即时通讯系统，支持群聊、私聊、文件传输等功能。

## 功能特性

- 用户注册、登录、修改密码、注销账号
- 群聊消息、私聊消息
- 文件传输（支持群聊和私聊）
- 群组管理（创建、删除、加入、退出）
- 群成员管理（踢人、禁言、解禁）
- 群管理员设置（群主可设置/取消管理员）
- 聊天记录查询

## 技术架构

- 后端：C语言 + epoll多路复用
- 协议：WebSocket (RFC 6455)
- 数据库：MySQL
- 前端：HTML + CSS + JavaScript

## 目录结构

```
├── server/                 # 服务端代码
│   ├── src/               # 源代码
│   │   ├── main.c         # 主程序入口
│   │   ├── socket.c       # WebSocket协议处理
│   │   ├── chat.c         # 业务逻辑处理
│   │   ├── user.c         # 用户操作
│   │   └── db.c           # 数据库操作
│   ├── include/           # 头文件
│   ├── files/             # 文件存储目录
│   └── Makefile           # 编译脚本
├── web/                    # 前端页面
│   ├── index.html         # 登录/注册页面
│   ├── chat.html          # 聊天主页面
│   ├── css/               # 样式文件
│   └── js/                # JavaScript脚本
├── sql/                    # 数据库脚本
│   └── chatroom.sql       # 建表语句
└── test/                   # 测试脚本
    └── file_test.py       # 文件传输测试
```

## 环境要求

- Linux 操作系统
- GCC 编译器
- MySQL 5.7+
- 依赖库：libmysqlclient, libssl, libjson-c

## 安装依赖

```bash
# Ubuntu/Debian
sudo apt install gcc make libmysqlclient-dev libssl-dev libjson-c-dev

# CentOS/RHEL
sudo yum install gcc make mysql-devel openssl-devel json-c-devel
```

## 数据库配置

1. 创建数据库和表：

```bash
mysql -u root -p < sql/chatroom.sql
```

2. 修改数据库连接配置（server/src/db.c）：

```c
#define DB_HOST "localhost"
#define DB_USER "root"
#define DB_PASS "your_password"
#define DB_NAME "chatroom"
```

## 编译运行

```bash
cd server
make clean
make
./chatserver
```

服务器默认监听 2500 端口。

## 使用方法

1. 启动服务器
2. 浏览器打开 `web/index.html`
3. 注册账号或使用默认账号登录
   - 默认管理员：admin / 123456

## 数据库设计

### users 表 - 用户信息
| 字段 | 类型 | 说明 |
|------|------|------|
| id | INT | 用户ID |
| username | VARCHAR(50) | 用户名 |
| password | VARCHAR(100) | 密码(MD5) |
| email | VARCHAR(100) | 邮箱 |
| role | TINYINT | 角色(0普通用户,1管理员) |

### chatgroups 表 - 群组信息
| 字段 | 类型 | 说明 |
|------|------|------|
| id | INT | 群组ID |
| name | VARCHAR(50) | 群组名称 |
| creater_id | INT | 创建者ID |

### group_members 表 - 群成员
| 字段 | 类型 | 说明 |
|------|------|------|
| group_id | INT | 群组ID |
| user_id | INT | 用户ID |
| is_admin | TINYINT | 是否管理员 |
| is_muted | TINYINT | 是否禁言 |

### chat_records 表 - 聊天记录
| 字段 | 类型 | 说明 |
|------|------|------|
| sender_id | INT | 发送者ID |
| receiver_id | INT | 接收者ID |
| receiver_type | TINYINT | 类型(0群聊,1私聊) |
| content | TEXT | 消息内容 |
| filepath | VARCHAR(255) | 文件路径 |

## WebSocket 消息格式

所有消息使用 JSON 格式，通过 `type` 字段区分消息类型：

```json
// 登录
{"type": "login", "username": "xxx", "password": "xxx"}

// 发送消息
{"type": "chat", "receiver_type": 0, "receiver_id": 1, "content": "hello"}

// 发送文件
{"type": "file", "receiver_type": 0, "receiver_id": 1, "filename": "test.txt", "filedata": "base64..."}
```

## 测试

文件传输性能测试：

```bash
cd test
pip install websocket-client
python3 file_test.py
```

## 许可证

MIT License
