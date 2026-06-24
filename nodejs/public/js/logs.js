let logEntries = [];
let logFilterLevel = 'ALL';
let autoScroll = true;

function initLogs() {
    const container = document.getElementById('log-container');
    if (!container) return;
    
    document.getElementById('log-level')?.addEventListener('change', (e) => {
        logFilterLevel = e.target.value;
        renderLogs();
    });
    
    document.getElementById('auto-scroll')?.addEventListener('change', (e) => {
        autoScroll = e.target.checked;
    });
    
    document.getElementById('clear-logs')?.addEventListener('click', () => {
        logEntries = [];
        renderLogs();
    });
    
    generateSampleLogs();
}

function generateSampleLogs() {
    const levels = ['INFO', 'INFO', 'WARN', 'ERROR'];
    const messages = [
        'Job job-001 started on node-001',
        'Processing image batch 12/100',
        'Node-002 heartbeat received',
        'Task image-process completed successfully',
        'WARNING: High memory usage on node-003 (91.2%)',
        'ERROR: Job job-004 failed: timeout exceeded',
        'Auto-scaling: adding node-005 to cluster',
        'INFO: New job job-006 submitted by admin',
        'INFO: Task data-scrape progress: 67%',
        'WARNING: Slow response from node-001 (latency 245ms)'
    ];
    
    levels.forEach((level, i) => {
        const entry = {
            level: level,
            message: messages[i % messages.length],
            timestamp: new Date(Date.now() - (10 - i) * 60000).toISOString()
        };
        logEntries.push(entry);
    });
    
    renderLogs();
}

function renderLogs() {
    const container = document.getElementById('log-container');
    if (!container) return;
    
    const filtered = logFilterLevel === 'ALL' 
        ? logEntries 
        : logEntries.filter(e => e.level === logFilterLevel);
    
    container.innerHTML = '';
    filtered.forEach(entry => {
        const div = document.createElement('div');
        div.className = 'log-entry';
        const time = new Date(entry.timestamp).toLocaleTimeString();
        div.innerHTML = `
            <span class="timestamp">${time}</span>
            <span class="level-${entry.level}">[${entry.level}]</span>
            <span class="message">${entry.message}</span>
        `;
        container.appendChild(div);
    });
    
    if (autoScroll) {
        container.scrollTop = container.scrollHeight;
    }
}

function addLogEntry(level, message) {
    const entry = {
        level: level,
        message: message,
        timestamp: new Date().toISOString()
    };
    logEntries.push(entry);
    if (logEntries.length > 500) {
        logEntries.shift();
    }
    renderLogs();
}

if (typeof socket !== 'undefined') {
    socket.on('event', (data) => {
        if (data.type === 'task_completed' || data.type === 'task_failed' || 
            data.type === 'node_join' || data.type === 'node_leave' || 
            data.type === 'auto_scale' || data.type === 'fault_detected') {
            const level = data.type === 'task_failed' || data.type === 'fault_detected' ? 'ERROR' :
                          data.type === 'node_leave' ? 'WARN' : 'INFO';
            addLogEntry(level, data.message);
        }
    });
}

document.addEventListener('DOMContentLoaded', initLogs);