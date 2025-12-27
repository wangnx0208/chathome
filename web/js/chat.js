const user_id = sessionStorage.getItem("user_id");
const username = sessionStorage.getItem("username");
const password = sessionStorage.getItem("password");
let user_role = 0;

// receiver_type: 0=群聊, 1=私聊 (和数据库一致)
const TYPE_GROUP = 0;
const TYPE_PRIVATE = 1;

let chatSelected = false;
let current_receiver_type = -1;
let current_receiver_id = -1;
let current_is_owner = false;
let isCurrentGroupAdmin = false;

if (!user_id || !username) {
    window.location.href = "index.html";
}
document.getElementById("current-user").innerText = username;

let ws = null;

function connectWebSocket() {
    ws = new WebSocket("ws://" + window.location.hostname + ":2500");
    ws.onopen = function() {
        document.getElementById("chat-status").innerText = "已连接";
        document.getElementById("chat-status").classList.remove("offline");
        ws.send(JSON.stringify({ type: "login", username: username, password: password || "" }));
    };
    ws.onclose = function() {
        document.getElementById("chat-status").innerText = "已断开";
        document.getElementById("chat-status").classList.add("offline");
        setTimeout(connectWebSocket, 3000);
    };
    ws.onerror = function() {};
    ws.onmessage = function(event) {
        let data = JSON.parse(event.data);
        switch(data.type) {
            case "login": handleLoginResponse(data); break;
            case "chat": handleChatMessage(data); break;
            case "file": handleFileMessage(data); break;
            case "online_users": renderOnlineUsers(data.users); break;
            case "group_list": renderGroupList(data.groups); break;
            case "history": handleHistoryResponse(data); break;
            case "create_group": case "delete_group": case "join_group": case "leave_group":
            case "add_member": case "remove_member": case "set_admin": case "remove_admin":
                alert(data.msg); if (data.code === 0) { ws.send(JSON.stringify({ type: "group_list" })); if (current_receiver_type === TYPE_GROUP) ws.send(JSON.stringify({ type: "group_members", group_id: current_receiver_id })); } break;
            case "group_members": renderGroupMembers(data.members); break;
            case "kicked": alert(data.msg); sessionStorage.clear(); window.location.href = "index.html"; break;
            case "delete_account": 
                if (data.code === 0) { alert("账号已注销"); sessionStorage.clear(); window.location.href = "index.html"; }
                else { alert(data.msg); }
                break;
            case "muted": case "unmuted": showSystemMessage(data.msg); break;
            case "error": showSystemMessage("错误: " + data.msg); break;
        }
    };
}

function handleLoginResponse(data) {
    if (data.code === 0) {
        user_role = data.role || 0;
        ws.send(JSON.stringify({ type: "online_users" }));
        ws.send(JSON.stringify({ type: "group_list" }));
    } else {
        alert("登录失败: " + data.msg);
        sessionStorage.clear();
        window.location.href = "index.html";
    }
}

function refreshOnlineUsers() {
    if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send(JSON.stringify({ type: "online_users" }));
    }
}

function handleChatMessage(data) {
    // 检查是否是当前聊天窗口的消息
    let isCurrentChat = false;
    if (data.receiver_type == TYPE_GROUP && current_receiver_type == TYPE_GROUP && data.receiver_id == current_receiver_id) {
        isCurrentChat = true;
    } else if (data.receiver_type == TYPE_PRIVATE && current_receiver_type == TYPE_PRIVATE) {
        if (data.sender_id == current_receiver_id || data.receiver_id == current_receiver_id || data.sender_id == user_id) {
            isCurrentChat = true;
        }
    }
    if (isCurrentChat) {
        renderMessage(data);
    }
}

function handleFileMessage(data) {
    let isCurrentChat = false;
    if (data.receiver_type == TYPE_GROUP && current_receiver_type == TYPE_GROUP && data.receiver_id == current_receiver_id) {
        isCurrentChat = true;
    } else if (data.receiver_type == TYPE_PRIVATE && current_receiver_type == TYPE_PRIVATE) {
        if (data.sender_id == current_receiver_id || data.receiver_id == current_receiver_id || data.sender_id == user_id) {
            isCurrentChat = true;
        }
    }
    if (isCurrentChat) {
        renderFileMessage(data);
    }
}

function handleHistoryResponse(data) {
    console.log("[DEBUG] handleHistoryResponse:", data);
    console.log("[DEBUG] current: type=" + current_receiver_type + ", id=" + current_receiver_id);
    
    // 确保是当前聊天的历史
    if (data.receiver_type != current_receiver_type || data.receiver_id != current_receiver_id) {
        console.log("[DEBUG] Ignoring history response - not current chat");
        return;
    }
    
    const box = document.getElementById("chat-box");
    box.innerHTML = "";
    const messages = (data.messages || []).reverse();
    console.log("[DEBUG] Rendering " + messages.length + " messages");
    if (messages.length === 0) {
        box.innerHTML = "<div class='msg-system'><span>暂无消息</span></div>";
    } else {
        messages.forEach(m => m.filepath ? renderFileMessage(m) : renderMessage(m));
    }
}

function renderGroupList(groups) {
    const list = document.getElementById("group-list");
    list.innerHTML = "";
    (groups || []).forEach(function(g) {
        const div = document.createElement("div");
        div.className = "chat-item" + (current_receiver_type == TYPE_GROUP && current_receiver_id == g.id ? " active" : "");
        div.onclick = function() { selectGroup(g.id, g.name, g.is_owner, g.is_admin, this); };
        div.innerHTML = '<div class="chat-avatar">群</div><div class="chat-info"><div class="chat-name">' + 
            escapeHtml(g.name) + (g.is_owner ? '<span class="user-role">[群主]</span>' : (g.is_admin ? '<span class="user-role">[管理]</span>' : '')) + 
            '</div><div class="chat-preview">ID: ' + g.id + '</div></div>';
        list.appendChild(div);
    });
}

function renderOnlineUsers(users) {
    const list = document.getElementById("user-list");
    list.innerHTML = "";
    users.forEach(function(u) {
        if (u.user_id != user_id) {
            const div = document.createElement("div");
            div.className = "chat-item" + (current_receiver_type == TYPE_PRIVATE && current_receiver_id == u.user_id ? " active" : "");
            div.onclick = function() { selectUser(u.user_id, u.username, this); };
            let roleText = u.role === 1 ? '<span class="user-role">[管理]</span>' : '';
            div.innerHTML = '<div class="chat-avatar private">' + u.username.charAt(0).toUpperCase() + '</div>' +
                '<div class="chat-info"><div class="chat-name">' + escapeHtml(u.username) + roleText + 
                '</div><div class="chat-preview">ID: ' + u.user_id + '</div></div>';
            list.appendChild(div);
        }
    });
}

function selectGroup(id, name, isOwner, isAdmin, el) {
    console.log("[DEBUG] selectGroup:", id, name, isOwner, isAdmin);
    chatSelected = true;
    current_receiver_type = TYPE_GROUP;
    current_receiver_id = id;
    current_is_owner = isOwner;
    isCurrentGroupAdmin = isAdmin || false;
    
    let titleEl = document.getElementById("chat-title");
    let headerBtns = document.getElementById("header-btns");
    let deleteBtn = document.getElementById("btn-delete-group");
    
    if (titleEl) titleEl.innerText = name;
    if (headerBtns) headerBtns.style.display = "flex";
    if (deleteBtn) deleteBtn.style.display = (isOwner || user_role === 1) ? "inline-block" : "none";
    
    enableChatInput();
    updateActiveItem(el);
    loadHistory();
}

function selectUser(id, name, el) {
    console.log("[DEBUG] selectUser:", id, name);
    chatSelected = true;
    current_receiver_type = TYPE_PRIVATE;
    current_receiver_id = id;
    current_is_owner = false;
    
    let titleEl = document.getElementById("chat-title");
    let headerBtns = document.getElementById("header-btns");
    
    if (titleEl) titleEl.innerText = name + " (私聊)";
    if (headerBtns) headerBtns.style.display = "none";
    
    enableChatInput();
    updateActiveItem(el);
    loadHistory();
}

function loadHistory() {
    console.log("[DEBUG] loadHistory called, type=" + current_receiver_type + ", id=" + current_receiver_id);
    document.getElementById("chat-box").innerHTML = "<div class='msg-system'><span>加载中...</span></div>";
    if (ws && ws.readyState === WebSocket.OPEN) {
        let msg = JSON.stringify({ type: "history", receiver_type: current_receiver_type, receiver_id: current_receiver_id });
        console.log("[WS] Sending:", msg);
        ws.send(msg);
    } else {
        console.log("[ERROR] WebSocket not ready");
    }
}

function enableChatInput() {
    let inputArea = document.getElementById("chat-input-area");
    let msgInput = document.getElementById("msg-input");
    let welcomeTip = document.getElementById("welcome-tip");
    
    if (inputArea) inputArea.classList.remove("disabled");
    if (msgInput) {
        msgInput.disabled = false;
        msgInput.placeholder = "输入消息，按Enter发送";
    }
    if (welcomeTip) welcomeTip.style.display = "none";
}

function updateActiveItem(el) {
    document.querySelectorAll(".chat-item").forEach(i => i.classList.remove("active"));
    if (el) el.classList.add("active");
}

function sendMessage() {
    if (!chatSelected) { alert("请先选择聊天对象"); return; }
    const input = document.getElementById("msg-input");
    const content = input.value.trim();
    if (!content) return;
    ws.send(JSON.stringify({ type: "chat", receiver_type: current_receiver_type, receiver_id: current_receiver_id, content: content }));
    input.value = "";
}

function sendFile() {
    if (!chatSelected) { alert("请先选择聊天对象"); return; }
    const file = document.getElementById("file-input").files[0];
    if (!file) return;
    if (file.size > 5*1024*1024) { alert("文件不能超过5MB"); return; }
    const reader = new FileReader();
    reader.onload = function(e) {
        ws.send(JSON.stringify({ type: "file", receiver_type: current_receiver_type, receiver_id: current_receiver_id, filename: file.name, filedata: e.target.result.split(",")[1] }));
        document.getElementById("file-input").value = "";
    };
    reader.readAsDataURL(file);
}

function renderMessage(data) {
    const box = document.getElementById("chat-box");
    // 移除加载提示
    let loading = box.querySelector(".msg-system");
    if (loading && loading.innerText.includes("加载")) loading.remove();
    
    const isSelf = data.sender_id == user_id;
    const div = document.createElement("div");
    div.className = "message" + (isSelf ? " self" : "");
    div.innerHTML = '<div class="msg-avatar">' + (data.sender_name || "?").charAt(0).toUpperCase() + '</div>' +
        '<div class="msg-body"><div class="msg-name">' + escapeHtml(data.sender_name || "") + '</div>' +
        '<div class="msg-bubble">' + escapeHtml(data.content || "") + '</div></div>';
    box.appendChild(div);
    box.scrollTop = box.scrollHeight;
}

function renderFileMessage(data) {
    const box = document.getElementById("chat-box");
    let loading = box.querySelector(".msg-system");
    if (loading && loading.innerText.includes("加载")) loading.remove();
    
    const isSelf = data.sender_id == user_id;
    const div = document.createElement("div");
    div.className = "message" + (isSelf ? " self" : "");
    const fname = data.filename || (data.content ? data.content.replace("[文件]", "") : "文件");
    div.innerHTML = '<div class="msg-avatar">' + (data.sender_name || "?").charAt(0).toUpperCase() + '</div>' +
        '<div class="msg-body"><div class="msg-name">' + escapeHtml(data.sender_name || "") + '</div>' +
        '<div class="msg-bubble">[文件] <a href="' + (data.filepath || "#") + '" target="_blank">' + escapeHtml(fname) + '</a></div></div>';
    box.appendChild(div);
    box.scrollTop = box.scrollHeight;
}

function showSystemMessage(msg) {
    const box = document.getElementById("chat-box");
    const div = document.createElement("div");
    div.className = "msg-system";
    div.innerHTML = '<span>' + escapeHtml(msg) + '</span>';
    box.appendChild(div);
    box.scrollTop = box.scrollHeight;
}

function escapeHtml(t) { if (!t) return ""; const d = document.createElement("div"); d.textContent = t; return d.innerHTML; }

// 弹窗
function showModal(id) { document.getElementById(id).classList.add("show"); }
function hideModal(id) { document.getElementById(id).classList.remove("show"); }
function showCreateGroup() { showModal("create-group-modal"); document.getElementById("group-name-input").value = ""; }
function createGroup() {
    const name = document.getElementById("group-name-input").value.trim();
    if (!name) { alert("请输入群名"); return; }
    ws.send(JSON.stringify({ type: "create_group", name: name }));
    hideModal("create-group-modal");
}

function deleteCurrentGroup() {
    if (current_receiver_type !== TYPE_GROUP) return;
    if (confirm("确定删除该群？")) ws.send(JSON.stringify({ type: "delete_group", group_id: current_receiver_id }));
}

function leaveCurrentGroup() {
    if (current_receiver_type !== TYPE_GROUP) return;
    if (confirm("确定退出该群？")) ws.send(JSON.stringify({ type: "leave_group", group_id: current_receiver_id }));
}

function showGroupMembers() {
    if (current_receiver_type !== TYPE_GROUP) return;
    ws.send(JSON.stringify({ type: "group_members", group_id: current_receiver_id }));
    showModal("members-modal");
}

function renderGroupMembers(members) {
    const list = document.getElementById("members-list");
    list.innerHTML = "";
    members.forEach(m => {
        const div = document.createElement("div");
        div.className = "member-item";
        let roleText = m.is_owner ? ' [群主]' : (m.is_admin ? ' [管理员]' : '');
        let btns = "";
        
        // 群主可以：踢人、禁言、解禁、设置/取消管理员（不能操作自己）
        if (current_is_owner && !m.is_owner && m.user_id != user_id) {
            btns = '<button onclick="removeMember(' + m.user_id + ')">踢人</button>';
            btns += '<button onclick="muteUser(' + m.user_id + ')" class="btn-mute">禁言</button>';
            btns += '<button onclick="unmuteUser(' + m.user_id + ')" class="btn-unmute">解禁</button>';
            if (m.is_admin) {
                btns += '<button onclick="removeAdmin(' + m.user_id + ')" class="btn-warning">取消管理</button>';
            } else {
                btns += '<button onclick="setAdmin(' + m.user_id + ')" class="btn-admin">设为管理</button>';
            }
        }
        // 群管理员可以：踢人、禁言、解禁（不能操作群主和其他管理员）
        else if (isCurrentGroupAdmin && !m.is_owner && !m.is_admin && m.user_id != user_id) {
            btns = '<button onclick="removeMember(' + m.user_id + ')">踢人</button>';
            btns += '<button onclick="muteUser(' + m.user_id + ')" class="btn-mute">禁言</button>';
            btns += '<button onclick="unmuteUser(' + m.user_id + ')" class="btn-unmute">解禁</button>';
        }
        
        div.innerHTML = '<span>' + escapeHtml(m.username) + roleText + '</span><div class="member-btns">' + btns + '</div>';
        list.appendChild(div);
    });
}

function muteUser(uid) { if (confirm("禁言该用户？")) ws.send(JSON.stringify({ type: "mute", target_id: uid, group_id: current_receiver_id })); }
function unmuteUser(uid) { if (confirm("解禁该用户？")) ws.send(JSON.stringify({ type: "unmute", target_id: uid, group_id: current_receiver_id })); }
function setAdmin(uid) { if (confirm("设为管理员？")) ws.send(JSON.stringify({ type: "set_admin", group_id: current_receiver_id, user_id: uid })); }
function removeAdmin(uid) { if (confirm("取消管理员？")) ws.send(JSON.stringify({ type: "remove_admin", group_id: current_receiver_id, user_id: uid })); }

function showAddMember() { if (current_receiver_type !== TYPE_GROUP) return; showModal("add-member-modal"); document.getElementById("add-member-id").value = ""; }
function addMember() {
    const uid = document.getElementById("add-member-id").value;
    if (!uid) { alert("请输入用户ID"); return; }
    ws.send(JSON.stringify({ type: "add_member", group_id: current_receiver_id, user_id: parseInt(uid) }));
    hideModal("add-member-modal");
}
function removeMember(uid) { if (confirm("确定移除该成员？")) ws.send(JSON.stringify({ type: "remove_member", group_id: current_receiver_id, user_id: uid })); hideModal("members-modal"); }

function logout() { if (confirm("确定退出登录？")) { if (ws) ws.send(JSON.stringify({ type: "logout" })); sessionStorage.clear(); window.location.href = "index.html"; } }

function deleteAccount() {
    if (confirm("确定注销账号？此操作不可恢复！")) {
        if (confirm("再次确认：注销后账号将被永久删除！")) {
            ws.send(JSON.stringify({ type: "delete_account" }));
        }
    }
}

document.getElementById("msg-input").addEventListener("keydown", function(e) { if (e.key === "Enter") sendMessage(); });
connectWebSocket();
