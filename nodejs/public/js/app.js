const API_URL = '/api/v1';
let socket = null;
let token = null;
let currentUser = null;

function initApp() {
    token = localStorage.getItem('agenx_token');
    if (token) {
        verifyToken(token);
    } else {
        showLogin();
    }
    
    setupNavigation();
    setupLogout();
}

function verifyToken(token) {
    fetch(`${API_URL}/auth/verify`, {
        headers: { 'Authorization': `Bearer ${token}` }
    })
    .then(res => res.json())
    .then(data => {
        if (data.valid) {
            currentUser = data.user;
            document.getElementById('user-name').textContent = currentUser.username;
            connectSocket();
            loadDashboard();
            loadNodes();
            loadJobs();
        } else {
            localStorage.removeItem('agenx_token');
            showLogin();
        }
    })
    .catch(() => {
        localStorage.removeItem('agenx_token');
        showLogin();
    });
}

function showLogin() {
    const loginHtml = `
        <div id="login-overlay" style="position:fixed;inset:0;background:#0a0e17;display:flex;align-items:center;justify-content:center;z-index:9999;">
            <div style="background:#111b26;padding:40px;border-radius:16px;border:1px solid #1a2a3a;width:360px;">
                <h2 style="margin-bottom:24px;text-align:center;background:linear-gradient(90deg,#00d4ff,#7b2ffc);-webkit-background-clip:text;-webkit-text-fill-color:transparent;">AGENX Login</h2>
                <input id="login-user" type="text" placeholder="Username" style="width:100%;padding:12px;margin-bottom:12px;background:#0d1a26;border:1px solid #1a2a3a;color:#e0e6ed;border-radius:8px;">
                <input id="login-pass" type="password" placeholder="Password" style="width:100%;padding:12px;margin-bottom:16px;background:#0d1a26;border:1px solid #1a2a3a;color:#e0e6ed;border-radius:8px;">
                <button id="login-btn" style="width:100%;padding:12px;background:linear-gradient(135deg,#00d4ff,#7b2ffc);border:none;border-radius:8px;color:#fff;font-size:16px;cursor:pointer;">Login</button>
                <div id="login-error" style="color:#ff4444;margin-top:12px;text-align:center;display:none;"></div>
            </div>
        </div>
    `;
    document.body.insertAdjacentHTML('beforeend', loginHtml);
    document.getElementById('login-btn').addEventListener('click', doLogin);
    document.getElementById('login-user').addEventListener('keydown', (e) => { if (e.key === 'Enter') doLogin(); });
    document.getElementById('login-pass').addEventListener('keydown', (e) => { if (e.key === 'Enter') doLogin(); });
}

function doLogin() {
    const username = document.getElementById('login-user').value;
    const password = document.getElementById('login-pass').value;
    const errorEl = document.getElementById('login-error');
    
    fetch(`${API_URL}/auth/login`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ username, password })
    })
    .then(res => res.json())
    .then(data => {
        if (data.token) {
            localStorage.setItem('agenx_token', data.token);
            token = data.token;
            currentUser = data;
            document.getElementById('login-overlay').remove();
            document.getElementById('user-name').textContent = data.username;
            connectSocket();
            loadDashboard();
            loadNodes();
            loadJobs();
        } else {
            errorEl.textContent = data.error || 'Login failed';
            errorEl.style.display = 'block';
        }
    })
    .catch(() => {
        errorEl.textContent = 'Network error';
        errorEl.style.display = 'block';
    });
}

function connectSocket() {
    socket = io({
        auth: { token: token }
    });
    
    socket.on('connect', () => {
        console.log('Socket connected');
        socket.emit('subscribe_events', { channel: 'all' });
    });
    
    socket.on('event', (data) => {
        addEventToStream(data);
    });
    
    socket.on('command_output', (data) => {
        if (window.terminalInstance) {
            window.terminalInstance.write(data.output);
        }
    });
    
    socket.on('disconnect', () => {
        console.log('Socket disconnected');
    });
}

function addEventToStream(data) {
    const stream = document.getElementById('event-stream');
    const item = document.createElement('div');
    item.className = 'event-item';
    const time = new Date(data.timestamp).toLocaleTimeString();
    item.innerHTML = `<span class="time">${time}</span><span class="type">[${data.type}]</span>${data.message}`;
    stream.prepend(item);
    if (stream.children.length > 50) {
        stream.removeChild(stream.lastChild);
    }
}

function setupNavigation() {
    document.querySelectorAll('.nav-links a').forEach(link => {
        link.addEventListener('click', (e) => {
            e.preventDefault();
            document.querySelectorAll('.nav-links a').forEach(a => a.classList.remove('active'));
            link.classList.add('active');
            const view = link.dataset.view;
            document.querySelectorAll('.view').forEach(v => v.classList.remove('active'));
            const target = document.getElementById(`view-${view}`);
            if (target) target.classList.add('active');
            if (view === 'topology') renderTopologyFull();
        });
    });
}

function setupLogout() {
    document.getElementById('logout-btn').addEventListener('click', () => {
        localStorage.removeItem('agenx_token');
        if (socket) socket.disconnect();
        location.reload();
    });
}

function loadDashboard() {
    fetch(`${API_URL}/metrics`, {
        headers: { 'Authorization': `Bearer ${token}` }
    })
    .then(res => res.json())
    .then(data => {
        document.getElementById('stat-cpu').textContent = data.total_cpu?.toFixed(1) + '%' || '0%';
        document.getElementById('stat-memory').textContent = data.total_memory?.toFixed(1) + '%' || '0%';
        document.getElementById('stat-tasks').textContent = (data.tasks_running || 0) + (data.tasks_queued || 0);
    })
    .catch(() => {});
    
    fetch(`${API_URL}/nodes`, {
        headers: { 'Authorization': `Bearer ${token}` }
    })
    .then(res => res.json())
    .then(data => {
        document.getElementById('stat-nodes').textContent = data.length || 0;
        renderHeatmap(data);
    })
    .catch(() => {});
}

function loadNodes() {
    fetch(`${API_URL}/nodes`, {
        headers: { 'Authorization': `Bearer ${token}` }
    })
    .then(res => res.json())
    .then(data => {
        const tbody = document.getElementById('node-table-body');
        tbody.innerHTML = '';
        data.forEach(node => {
            const statusClass = node.status === 'online' ? 'status-online' : 
                               node.status === 'degraded' ? 'status-degraded' : 'status-offline';
            const labels = Object.entries(node.labels || {}).map(([k,v]) => `${k}=${v}`).join(', ') || '-';
            tbody.innerHTML += `
                <tr>
                    <td>${node.node_id}</td>
                    <td><span class="status-badge ${statusClass}">${node.status}</span></td>
                    <td>${node.cpu_load?.toFixed(1) || '0'}%</td>
                    <td>${node.memory_load?.toFixed(1) || '0'}%</td>
                    <td>${node.tasks || 0}</td>
                    <td>${labels}</td>
                </tr>
            `;
        });
    })
    .catch(() => {});
}

function loadJobs() {
    fetch(`${API_URL}/jobs`, {
        headers: { 'Authorization': `Bearer ${token}` }
    })
    .then(res => res.json())
    .then(data => {
        const tbody = document.getElementById('job-table-body');
        tbody.innerHTML = '';
        data.forEach(job => {
            const statusClass = job.status === 'running' ? 'status-running' :
                               job.status === 'completed' ? 'status-completed' :
                               job.status === 'queued' ? 'status-queued' :
                               job.status === 'failed' ? 'status-failed' : '';
            tbody.innerHTML += `
                <tr>
                    <td>${job.id}</td>
                    <td>${job.name}</td>
                    <td><span class="status-badge ${statusClass}">${job.status}</span></td>
                    <td>${job.node || '-'}</td>
                    <td>${new Date(job.created_at).toLocaleString()}</td>
                    <td>
                        <button class="btn-secondary" onclick="viewJobLogs('${job.id}')">Logs</button>
                        ${job.status === 'running' ? `<button class="btn-secondary" onclick="cancelJob('${job.id}')">Cancel</button>` : ''}
                        ${job.status === 'failed' ? `<button class="btn-secondary" onclick="retryJob('${job.id}')">Retry</button>` : ''}
                    </td>
                </tr>
            `;
        });
    })
    .catch(() => {});
}

function viewJobLogs(jobId) {
    fetch(`${API_URL}/jobs/${jobId}/logs`, {
        headers: { 'Authorization': `Bearer ${token}` }
    })
    .then(res => res.json())
    .then(data => {
        const container = document.getElementById('log-container');
        container.innerHTML = '';
        data.logs.forEach(log => {
            container.innerHTML += `<div class="log-entry"><span class="timestamp">${new Date().toLocaleTimeString()}</span><span class="message">${log}</span></div>`;
        });
        document.querySelector('[data-view="logs"]').click();
    })
    .catch(() => {});
}

function cancelJob(jobId) {
    if (!confirm(`Cancel job ${jobId}?`)) return;
    fetch(`${API_URL}/jobs/${jobId}`, {
        method: 'DELETE',
        headers: { 'Authorization': `Bearer ${token}` }
    })
    .then(() => loadJobs())
    .catch(() => {});
}

function retryJob(jobId) {
    fetch(`${API_URL}/jobs/${jobId}/retry`, {
        method: 'POST',
        headers: { 'Authorization': `Bearer ${token}` }
    })
    .then(() => loadJobs())
    .catch(() => {});
}

document.getElementById('submit-job-btn')?.addEventListener('click', () => {
    const name = prompt('Job name:');
    if (!name) return;
    const type = prompt('Job type (image_processing/data_scraping/ai_inference/custom):', 'custom');
    fetch(`${API_URL}/jobs`, {
        method: 'POST',
        headers: {
            'Content-Type': 'application/json',
            'Authorization': `Bearer ${token}`
        },
        body: JSON.stringify({ name, type, params: {}, labels: {} })
    })
    .then(() => loadJobs())
    .catch(() => {});
});

document.getElementById('job-filter')?.addEventListener('change', (e) => {
    const status = e.target.value;
    fetch(`${API_URL}/jobs?status=${status}`, {
        headers: { 'Authorization': `Bearer ${token}` }
    })
    .then(res => res.json())
    .then(data => {
        const tbody = document.getElementById('job-table-body');
        tbody.innerHTML = '';
        data.forEach(job => {
            const statusClass = job.status === 'running' ? 'status-running' :
                               job.status === 'completed' ? 'status-completed' :
                               job.status === 'queued' ? 'status-queued' :
                               job.status === 'failed' ? 'status-failed' : '';
            tbody.innerHTML += `
                <tr>
                    <td>${job.id}</td>
                    <td>${job.name}</td>
                    <td><span class="status-badge ${statusClass}">${job.status}</span></td>
                    <td>${job.node || '-'}</td>
                    <td>${new Date(job.created_at).toLocaleString()}</td>
                    <td>
                        <button class="btn-secondary" onclick="viewJobLogs('${job.id}')">Logs</button>
                        ${job.status === 'running' ? `<button class="btn-secondary" onclick="cancelJob('${job.id}')">Cancel</button>` : ''}
                        ${job.status === 'failed' ? `<button class="btn-secondary" onclick="retryJob('${job.id}')">Retry</button>` : ''}
                    </td>
                </tr>
            `;
        });
    })
    .catch(() => {});
});

initApp();