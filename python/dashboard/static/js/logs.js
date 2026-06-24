let logEntries = [], filterLevel = 'ALL', autoScroll = true;
function initLogs() {
    document.getElementById('log-level')?.addEventListener('change', e => { filterLevel = e.target.value; renderLogs(); });
    document.getElementById('auto-scroll')?.addEventListener('change', e => { autoScroll = e.target.checked; });
    document.getElementById('clear-logs')?.addEventListener('click', () => { logEntries = []; renderLogs(); });
    generateSampleLogs();
}
function generateSampleLogs() {
    const levels = ['INFO','INFO','WARN','ERROR'];
    const msgs = ['Job job-001 started','Processing batch 12/100','High memory on node-003','Job job-004 failed: timeout'];
    levels.forEach((l,i) => logEntries.push({ level:l, message:msgs[i%msgs.length], timestamp:new Date().toISOString() }));
    renderLogs();
}
function renderLogs() {
    const container = document.getElementById('log-container');
    if (!container) return;
    const filtered = filterLevel === 'ALL' ? logEntries : logEntries.filter(e => e.level === filterLevel);
    container.innerHTML = '';
    filtered.forEach(e => {
        const div = document.createElement('div');
        div.className = 'log-entry';
        div.innerHTML = `<span class="timestamp">${new Date(e.timestamp).toLocaleTimeString()}</span><span class="level-${e.level}">[${e.level}]</span><span class="message">${e.message}</span>`;
        container.appendChild(div);
    });
    if (autoScroll) container.scrollTop = container.scrollHeight;
}
function addLogEntry(level, message) {
    logEntries.push({ level, message, timestamp:new Date().toISOString() });
    if (logEntries.length > 500) logEntries.shift();
    renderLogs();
}
document.addEventListener('DOMContentLoaded', initLogs);