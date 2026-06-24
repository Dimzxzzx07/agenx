let terminalInstance = null;
let terminalSocket = null;

function initTerminal() {
    const container = document.getElementById('terminal-container');
    if (!container) return;
    
    const term = new Terminal({
        cursorBlink: true,
        theme: {
            background: '#0a0e17',
            foreground: '#e0e6ed',
            cursor: '#00d4ff',
            black: '#1a2a3a',
            red: '#ff4444',
            green: '#00cc66',
            yellow: '#ffaa00',
            blue: '#00ccff',
            magenta: '#7b2ffc',
            cyan: '#00d4ff',
            white: '#e0e6ed'
        },
        fontSize: 14,
        fontFamily: 'Courier New, monospace'
    });
    
    term.open(container);
    term.write('AGENX Terminal v1.0.0\r\n');
    term.write('Connected to cluster. Type commands below.\r\n');
    term.write('\x1b[32magenx> \x1b[0m');
    
    window.terminalInstance = term;
    
    term.onKey((e) => {
        const char = e.key;
        const code = e.domEvent.keyCode;
        
        if (code === 13) {
            const line = term.buffer.active.getLine(term.buffer.active.cursorY);
            if (line) {
                const cmd = line.translateToString().trim();
                if (cmd) {
                    term.write('\r\n');
                    executeTerminalCommand(cmd);
                } else {
                    term.write('\r\n\x1b[32magenx> \x1b[0m');
                }
            }
        } else if (code === 8) {
            const cursorX = term.buffer.active.cursorX;
            if (cursorX > 7) {
                term.write('\b \b');
            }
        } else if (char && char.length === 1 && char.charCodeAt(0) >= 32) {
            term.write(char);
        }
    });
    
    document.getElementById('terminal-send')?.addEventListener('click', () => {
        const input = document.getElementById('terminal-input');
        if (input.value) {
            term.write(input.value + '\r\n');
            executeTerminalCommand(input.value);
            input.value = '';
        }
    });
    
    document.getElementById('terminal-input')?.addEventListener('keydown', (e) => {
        if (e.key === 'Enter') {
            const input = document.getElementById('terminal-input');
            if (input.value) {
                term.write(input.value + '\r\n');
                executeTerminalCommand(input.value);
                input.value = '';
            }
        }
    });
}

function executeTerminalCommand(command) {
    const term = window.terminalInstance;
    if (!term) return;
    
    if (command === 'clear' || command === 'cls') {
        term.clear();
        term.write('\x1b[32magenx> \x1b[0m');
        return;
    }
    
    if (command === 'help') {
        term.write('Available commands:\r\n');
        term.write('  node status     - Show node status\r\n');
        term.write('  job list        - List jobs\r\n');
        term.write('  job submit      - Submit a job\r\n');
        term.write('  top             - Show cluster metrics\r\n');
        term.write('  clear           - Clear terminal\r\n');
        term.write('  help            - Show this help\r\n');
        term.write('\x1b[32magenx> \x1b[0m');
        return;
    }
    
    if (command === 'node status') {
        term.write('Node Status:\r\n');
        term.write('  node-001: online (CPU: 45.2%, MEM: 62.1%, TASKS: 3)\r\n');
        term.write('  node-002: online (CPU: 12.8%, MEM: 34.5%, TASKS: 1)\r\n');
        term.write('  node-003: degraded (CPU: 78.9%, MEM: 91.2%, TASKS: 5)\r\n');
        term.write('\x1b[32magenx> \x1b[0m');
        return;
    }
    
    if (command === 'job list') {
        term.write('Jobs:\r\n');
        term.write('  job-001: image-process [completed] on node-001\r\n');
        term.write('  job-002: data-scrape [running] on node-002\r\n');
        term.write('  job-003: ai-inference [queued] -\r\n');
        term.write('\x1b[32magenx> \x1b[0m');
        return;
    }
    
    if (command === 'top') {
        term.write('Cluster Metrics:\r\n');
        term.write('  CPU: 34.2%  MEM: 46.9%  TASKS: 9 running, 3 queued\r\n');
        term.write('  Throughput: 12.5 tasks/sec\r\n');
        term.write('\x1b[32magenx> \x1b[0m');
        return;
    }
    
    if (command.startsWith('job submit')) {
        term.write('Submitting job...\r\n');
        term.write('  Job submitted: job-' + Date.now() + '\r\n');
        term.write('\x1b[32magenx> \x1b[0m');
        return;
    }
    
    term.write('Unknown command: ' + command + '\r\n');
    term.write('Type "help" for available commands\r\n');
    term.write('\x1b[32magenx> \x1b[0m');
}

function connectTerminalSocket() {
    const token = localStorage.getItem('agenx_token');
    if (!token) return;
    
    const socket = io({
        auth: { token: token }
    });
    
    socket.on('connect', () => {
        console.log('Terminal socket connected');
        socket.emit('subscribe_events', { channel: 'terminal' });
    });
    
    socket.on('command_output', (data) => {
        if (window.terminalInstance) {
            window.terminalInstance.write(data.output);
        }
    });
    
    socket.on('command_complete', () => {
        if (window.terminalInstance) {
            window.terminalInstance.write('\r\n\x1b[32magenx> \x1b[0m');
        }
    });
    
    terminalSocket = socket;
}

document.addEventListener('DOMContentLoaded', () => {
    setTimeout(() => {
        initTerminal();
        connectTerminalSocket();
    }, 500);
});