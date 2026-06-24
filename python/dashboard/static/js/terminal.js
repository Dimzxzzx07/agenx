let term = null;
function initTerminal() {
    const container = document.getElementById('terminal-container');
    if (!container) return;
    term = new Terminal({ cursorBlink: true, theme: { background:'#0a0e17', foreground:'#e0e6ed', cursor:'#00d4ff' }, fontSize:14, fontFamily:'Courier New, monospace' });
    term.open(container);
    term.write('AGENX Terminal v1.0.0\r\n\x1b[32magenx> \x1b[0m');
    window.terminalInstance = term;
    term.onKey(e => {
        if (e.domEvent.keyCode === 13) {
            const line = term.buffer.active.getLine(term.buffer.active.cursorY);
            if (line) { const cmd = line.translateToString().trim(); if (cmd) { term.write('\r\n'); executeCommand(cmd); } else { term.write('\r\n\x1b[32magenx> \x1b[0m'); } }
        } else if (e.domEvent.keyCode === 8) { const cx = term.buffer.active.cursorX; if (cx > 7) term.write('\b \b'); }
        else if (e.key.length === 1 && e.key.charCodeAt(0) >= 32) term.write(e.key);
    });
}
function executeCommand(cmd) {
    if (cmd === 'clear') { term.clear(); term.write('\x1b[32magenx> \x1b[0m'); return; }
    if (cmd === 'help') { term.write('Commands: node status, job list, job submit, top, clear, help\r\n'); term.write('\x1b[32magenx> \x1b[0m'); return; }
    if (cmd === 'node status') { term.write('node-001 online CPU:45.2% MEM:62.1%\r\nnode-002 online CPU:12.8% MEM:34.5%\r\nnode-003 degraded CPU:78.9% MEM:91.2%\r\n'); term.write('\x1b[32magenx> \x1b[0m'); return; }
    if (cmd === 'job list') { term.write('job-001 image-process completed on node-001\r\njob-002 data-scrape running on node-002\r\njob-003 ai-inference queued\r\n'); term.write('\x1b[32magenx> \x1b[0m'); return; }
    if (cmd === 'top') { term.write('CPU:34.2% MEM:46.9% TASKS:9 running,3 queued\r\n'); term.write('\x1b[32magenx> \x1b[0m'); return; }
    if (cmd.startsWith('job submit')) { term.write('Submitting job...\r\nJob submitted: job-'+Date.now()+'\r\n'); term.write('\x1b[32magenx> \x1b[0m'); return; }
    term.write('Unknown command\r\n\x1b[32magenx> \x1b[0m');
}
document.addEventListener('DOMContentLoaded', () => { setTimeout(initTerminal, 500); });