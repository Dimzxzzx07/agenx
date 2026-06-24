const express = require('express');
const http = require('http');
const socketIo = require('socket.io');
const cors = require('cors');
const jwt = require('jsonwebtoken');
const yaml = require('yaml');
const fs = require('fs');
const path = require('path');
const { spawn } = require('child_process');

const app = express();
const server = http.createServer(app);
const io = socketIo(server, {
    cors: {
        origin: '*',
        methods: ['GET', 'POST']
    }
});

const PORT = process.env.PORT || 3000;
const API_PORT = 8080;
const SECRET_KEY = process.env.SECRET_KEY || 'agenx-secret-key-2026';

app.use(cors());
app.use(express.json());
app.use(express.static('public'));

const USERS = {
    'admin': { password: 'admin123', role: 'admin' },
    'user': { password: 'user123', role: 'user' }
};

function generateToken(username, role) {
    return jwt.sign({ username, role }, SECRET_KEY, { expiresIn: '24h' });
}

function verifyToken(token) {
    try {
        return jwt.verify(token, SECRET_KEY);
    } catch {
        return null;
    }
}

function authMiddleware(req, res, next) {
    const token = req.headers.authorization;
    if (!token) {
        return res.status(401).json({ error: 'Token required' });
    }
    const decoded = verifyToken(token.split(' ')[1]);
    if (!decoded) {
        return res.status(401).json({ error: 'Invalid token' });
    }
    req.user = decoded;
    next();
}

app.post('/api/v1/auth/login', (req, res) => {
    const { username, password } = req.body;
    if (USERS[username] && USERS[username].password === password) {
        const token = generateToken(username, USERS[username].role);
        res.json({ token, username, role: USERS[username].role });
    } else {
        res.status(401).json({ error: 'Invalid credentials' });
    }
});

app.get('/api/v1/auth/verify', authMiddleware, (req, res) => {
    res.json({ valid: true, user: req.user });
});

app.get('/api/v1/nodes', authMiddleware, async (req, res) => {
    try {
        const response = await fetch(`http://127.0.0.1:${API_PORT}/api/v1/nodes`);
        const data = await response.json();
        res.json(data);
    } catch {
        res.json([
            { node_id: 'node-001', hostname: 'worker1.local', status: 'online', cpu_load: 45.2, memory_load: 62.1, uptime: 3600 },
            { node_id: 'node-002', hostname: 'worker2.local', status: 'online', cpu_load: 12.8, memory_load: 34.5, uptime: 7200 },
            { node_id: 'node-003', hostname: 'worker3.local', status: 'degraded', cpu_load: 78.9, memory_load: 91.2, uptime: 1800 }
        ]);
    }
});

app.get('/api/v1/jobs', authMiddleware, async (req, res) => {
    try {
        const response = await fetch(`http://127.0.0.1:${API_PORT}/api/v1/jobs`);
        const data = await response.json();
        res.json(data);
    } catch {
        res.json([
            { id: 'job-001', name: 'image-process', status: 'completed', node: 'node-001', created_at: '2026-01-15T10:30:00Z' },
            { id: 'job-002', name: 'data-scrape', status: 'running', node: 'node-002', created_at: '2026-01-15T10:35:00Z' },
            { id: 'job-003', name: 'ai-inference', status: 'queued', node: null, created_at: '2026-01-15T10:40:00Z' }
        ]);
    }
});

app.post('/api/v1/jobs', authMiddleware, async (req, res) => {
    const task = {
        id: 'job-' + Date.now(),
        name: req.body.name || 'untitled',
        type: req.body.type || 'custom',
        status: 'queued',
        pipeline_yaml: req.body.pipeline_yaml || '',
        params: req.body.params || {},
        labels: req.body.labels || {},
        dependencies: req.body.dependencies || []
    };
    try {
        const response = await fetch(`http://127.0.0.1:${API_PORT}/api/v1/jobs`, {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify(task)
        });
        const data = await response.json();
        res.json(data);
    } catch {
        res.json({ id: task.id, status: 'submitted' });
    }
});

app.get('/api/v1/jobs/:id/logs', authMiddleware, async (req, res) => {
    const jobId = req.params.id;
    try {
        const response = await fetch(`http://127.0.0.1:${API_PORT}/api/v1/jobs/${jobId}/logs`);
        const data = await response.json();
        res.json(data);
    } catch {
        res.json({ job_id: jobId, logs: ['[INFO] Job started', '[INFO] Processing', '[INFO] Completed'] });
    }
});

app.delete('/api/v1/jobs/:id', authMiddleware, async (req, res) => {
    const jobId = req.params.id;
    try {
        const response = await fetch(`http://127.0.0.1:${API_PORT}/api/v1/jobs/${jobId}`, {
            method: 'DELETE'
        });
        const data = await response.json();
        res.json(data);
    } catch {
        res.json({ status: 'cancelled' });
    }
});

app.post('/api/v1/jobs/:id/retry', authMiddleware, async (req, res) => {
    const jobId = req.params.id;
    try {
        const response = await fetch(`http://127.0.0.1:${API_PORT}/api/v1/jobs/${jobId}/retry`, {
            method: 'POST'
        });
        const data = await response.json();
        res.json(data);
    } catch {
        res.json({ status: 'retrying' });
    }
});

app.get('/api/v1/metrics', authMiddleware, async (req, res) => {
    try {
        const response = await fetch(`http://127.0.0.1:${API_PORT}/api/v1/metrics`);
        const data = await response.json();
        res.json(data);
    } catch {
        res.json({ total_cpu: 34.2, total_memory: 46.9, tasks_running: 9, tasks_queued: 3, throughput: 12.5 });
    }
});

app.get('/api/v1/events', authMiddleware, async (req, res) => {
    try {
        const response = await fetch(`http://127.0.0.1:${API_PORT}/api/v1/events`);
        const data = await response.json();
        res.json(data);
    } catch {
        res.json([]);
    }
});

io.use((socket, next) => {
    const token = socket.handshake.auth.token;
    if (!token) {
        return next(new Error('Authentication required'));
    }
    const decoded = verifyToken(token);
    if (!decoded) {
        return next(new Error('Invalid token'));
    }
    socket.user = decoded;
    next();
});

io.on('connection', (socket) => {
    console.log('Client connected:', socket.id);
    
    socket.emit('connected', { status: 'ok', user: socket.user });
    
    socket.on('subscribe_events', (data) => {
        console.log('Subscribed to events:', data);
        socket.emit('subscribed', { status: 'ok' });
    });
    
    socket.on('execute_command', (data) => {
        const { command } = data;
        console.log('Executing command:', command);
        const proc = spawn('agenx-cli', command.split(' '));
        let output = '';
        proc.stdout.on('data', (chunk) => {
            output += chunk.toString();
            socket.emit('command_output', { output: chunk.toString() });
        });
        proc.stderr.on('data', (chunk) => {
            socket.emit('command_output', { output: chunk.toString(), isError: true });
        });
        proc.on('close', () => {
            socket.emit('command_complete', { output });
        });
    });
    
    socket.on('disconnect', () => {
        console.log('Client disconnected:', socket.id);
    });
});

function eventEmitter() {
    setInterval(() => {
        io.emit('event', {
            type: 'metrics_update',
            message: 'Cluster metrics updated',
            timestamp: Date.now(),
            data: {
                cpu: 34.2 + Math.random() * 10,
                memory: 46.9 + Math.random() * 10,
                tasks: 9 + Math.floor(Math.random() * 5)
            }
        });
    }, 3000);
}

eventEmitter();

server.listen(PORT, () => {
    console.log(`AGENX Node.js Dashboard running on port ${PORT}`);
    console.log(`API proxy to C++ core on port ${API_PORT}`);
});