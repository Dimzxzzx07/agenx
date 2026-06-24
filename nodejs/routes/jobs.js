const express = require('express');
const router = express.Router();
const auth = require('../middleware/auth');

router.get('/', auth, async (req, res) => {
    try {
        const resp = await fetch('http://127.0.0.1:8080/api/v1/jobs');
        const data = await resp.json();
        res.json(data);
    } catch {
        res.json([
            { id: 'job-001', name: 'image-process', status: 'completed', node: 'node-001', created_at: '2026-01-15T10:30:00Z' }
        ]);
    }
});

router.post('/', auth, async (req, res) => {
    const task = { id: 'job-' + Date.now(), ...req.body, status: 'queued' };
    try {
        const resp = await fetch('http://127.0.0.1:8080/api/v1/jobs', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(task) });
        const data = await resp.json();
        res.json(data);
    } catch {
        res.json({ id: task.id, status: 'submitted' });
    }
});

router.get('/:id/logs', auth, async (req, res) => {
    try {
        const resp = await fetch(`http://127.0.0.1:8080/api/v1/jobs/${req.params.id}/logs`);
        const data = await resp.json();
        res.json(data);
    } catch {
        res.json({ job_id: req.params.id, logs: ['[INFO] Job started', '[INFO] Completed'] });
    }
});

router.delete('/:id', auth, async (req, res) => {
    try {
        const resp = await fetch(`http://127.0.0.1:8080/api/v1/jobs/${req.params.id}`, { method: 'DELETE' });
        const data = await resp.json();
        res.json(data);
    } catch {
        res.json({ status: 'cancelled' });
    }
});

router.post('/:id/retry', auth, async (req, res) => {
    try {
        const resp = await fetch(`http://127.0.0.1:8080/api/v1/jobs/${req.params.id}/retry`, { method: 'POST' });
        const data = await resp.json();
        res.json(data);
    } catch {
        res.json({ status: 'retrying' });
    }
});

module.exports = router;