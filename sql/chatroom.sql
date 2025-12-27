CREATE DATABASE IF NOT EXISTS chatroom DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;

USE chatroom;

DROP TABLE IF EXISTS users;
CREATE TABLE users (
    id INT PRIMARY KEY AUTO_INCREMENT, 
    username VARCHAR(50) UNIQUE NOT NULL COMMENT '用户名',
    password VARCHAR(100) NOT NULL COMMENT '密码',
    email VARCHAR(100) NOT NULL COMMENT '邮箱',
    role TINYINT DEFAULT 0 COMMENT '0普通用户，1群主',
    status TINYINT DEFAULT 0 COMMENT '0离线，1在线，2禁言',
    createtime TIMESTAMP DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间'
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

DROP TABLE IF EXISTS chat_records;
CREATE TABLE chat_records (
    id BIGINT PRIMARY KEY AUTO_INCREMENT,
    sender_id INT NOT NULL COMMENT '发送者ID',
    receiver_id INT NOT NULL COMMENT '接收者ID',
    receiver_type TINYINT NOT NULL COMMENT '接收者类型，0群聊，1私聊',
    content TEXT NOT NULL COMMENT '信息内容',
    sendtime TIMESTAMP DEFAULT CURRENT_TIMESTAMP COMMENT '发送时间',
    filepath VARCHAR(255) DEFAULT NULL COMMENT '文件路径',
    FOREIGN KEY (sender_id) REFERENCES users(id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

DROP TABLE IF EXISTS chatgroups;
CREATE TABLE chatgroups (
    id INT PRIMARY KEY AUTO_INCREMENT, 
    name VARCHAR(50) UNIQUE NOT NULL COMMENT '群组名称',
    creater_id INT NOT NULL COMMENT '创建者ID',
    createtime TIMESTAMP DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
    FOREIGN KEY (creater_id) REFERENCES users(id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 群组成员表
DROP TABLE IF EXISTS group_members;
CREATE TABLE group_members (
    id INT PRIMARY KEY AUTO_INCREMENT,
    group_id INT NOT NULL COMMENT '群组ID',
    user_id INT NOT NULL COMMENT '用户ID',
    is_admin TINYINT DEFAULT 0 COMMENT '0普通成员，1群管理员',
    is_muted TINYINT DEFAULT 0 COMMENT '0正常，1禁言',
    join_time TIMESTAMP DEFAULT CURRENT_TIMESTAMP COMMENT '加入时间',
    UNIQUE KEY (group_id, user_id),
    FOREIGN KEY (group_id) REFERENCES chatgroups(id) ON DELETE CASCADE,
    FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- 初始化数据 
INSERT INTO users (username, password, email, role) VALUES ('admin', 'e10adc3949ba59abbe56e057f20f883e', 'admin@localhost', 1);
INSERT INTO chatgroups (name, creater_id) VALUES ('相亲相爱一家人', 1);
INSERT INTO group_members (group_id, user_id) VALUES (1, 1);