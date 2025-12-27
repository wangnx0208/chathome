// WebSocket 连接
let ws = null;

function initWebSocket() {
    if (ws && ws.readyState === WebSocket.OPEN) return;
    
    ws = new WebSocket("ws://" + window.location.hostname + ":2500");
    
    ws.onopen = function() {
        console.log("WebSocket连接成功");
    };
    
    ws.onclose = function() {
        console.log("WebSocket连接断开");
    };
    
    ws.onerror = function() {
        showMessage("login-msg", "无法连接服务器，请检查服务器是否启动", "error");
    };
}

window.onload = function() {
    initWebSocket();
};

// 切换标签页
function switchTab(tabname) {
    document.querySelectorAll('.form').forEach(f => f.classList.remove('active'));
    document.querySelectorAll('.tab-btn').forEach(b => b.classList.remove('active'));
    document.getElementById(tabname).classList.add('active');
    event.target.classList.add('active');
    
    // 隐藏所有消息
    document.querySelectorAll('.msg').forEach(m => m.style.display = 'none');
}

// 显示消息
function showMessage(elementId, msg, type) {
    const el = document.getElementById(elementId);
    el.textContent = msg;
    el.className = "msg " + type;
    el.style.display = "block";
}

// 登录
function login() {
    const username = document.getElementById('login-username').value.trim();
    const password = document.getElementById('login-password').value;
    
    if (!username || !password) {
        showMessage("login-msg", "请输入用户名和密码", "error");
        return;
    }

    if (!ws || ws.readyState !== WebSocket.OPEN) {
        showMessage("login-msg", "正在连接服务器，请稍后重试", "error");
        initWebSocket();
        return;
    }

    ws.send(JSON.stringify({
        type: "login",
        username: username,
        password: password
    }));

    ws.onmessage = function(event) {
        const data = JSON.parse(event.data);
        if (data.type === "login") {
            if (data.code === 0) {
                sessionStorage.setItem("user_id", data.user_id);
                sessionStorage.setItem("username", data.username);
                sessionStorage.setItem("password", password);
                showMessage("login-msg", "登录成功，正在跳转...", "success");
                setTimeout(function() {
                    window.location.href = "chat.html";
                }, 500);
            } else {
                showMessage("login-msg", data.msg || "登录失败", "error");
            }
        }
    };
}

// 注册
function register() {
    const username = document.getElementById('reg-username').value.trim();
    const password = document.getElementById('reg-password').value;
    const email = document.getElementById('reg-email').value.trim();
    
    if (!username || !password || !email) {
        showMessage("reg-msg", "请填写完整信息", "error");
        return;
    }

    if (!ws || ws.readyState !== WebSocket.OPEN) {
        showMessage("reg-msg", "正在连接服务器，请稍后重试", "error");
        initWebSocket();
        return;
    }

    ws.send(JSON.stringify({
        type: "register",
        username: username,
        password: password,
        email: email
    }));

    ws.onmessage = function(event) {
        const data = JSON.parse(event.data);
        if (data.type === "register") {
            if (data.code === 0) {
                showMessage("reg-msg", "注册成功，请登录", "success");
                setTimeout(function() {
                    switchTab('login');
                    document.querySelector('.tab-btn').click();
                }, 1500);
            } else {
                showMessage("reg-msg", data.msg || "注册失败", "error");
            }
        }
    };
}

// 找回密码
function forget() {
    const username = document.getElementById('forget-username').value.trim();
    const email = document.getElementById('forget-email').value.trim();
    const newpwd = document.getElementById('forget-newpwd').value;
    
    if (!username || !email || !newpwd) {
        showMessage("forget-msg", "请填写完整信息", "error");
        return;
    }

    if (!ws || ws.readyState !== WebSocket.OPEN) {
        showMessage("forget-msg", "正在连接服务器，请稍后重试", "error");
        initWebSocket();
        return;
    }

    ws.send(JSON.stringify({
        type: "changepwd",
        username: username,
        email: email,
        new_password: newpwd
    }));

    ws.onmessage = function(event) {
        const data = JSON.parse(event.data);
        if (data.type === "changepwd") {
            if (data.code === 0) {
                showMessage("forget-msg", "密码重置成功，请登录", "success");
                setTimeout(function() {
                    switchTab('login');
                    document.querySelector('.tab-btn').click();
                }, 1500);
            } else {
                showMessage("forget-msg", data.msg || "重置失败", "error");
            }
        }
    };
}

// 回车登录
document.addEventListener('keydown', function(e) {
    if (e.key === 'Enter') {
        const activeForm = document.querySelector('.form.active');
        if (activeForm.id === 'login') login();
        else if (activeForm.id === 'register') register();
        else if (activeForm.id === 'forget') forget();
    }
});
