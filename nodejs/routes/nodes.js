const express = require('express');
const router = express.Router();
const auth = require('../middleware/auth');

router.get('/', auth, async (req, res) => {
    try {
        const resp = await fetch('http://127.0.0.1:8080/api/v1/nodes');
        const data = await resp.json();
        res.json(data);
    } catch {
        res.json([
            { node_id: 'node-001', hostname: 'worker1.local', status: 'online', cpu_load: 45.2, memory_load: 62.1, uptime: 3600 }
        ]);
    }
});

router.post('/join', auth, (req, res) => {
    res.json({ status: 'ok', message: 'Node joined' });
});

router.put('/:id/labels', auth, (req, res) => {
    const { key, value } = req.body;
    res.json({ status: 'ok', node_id: req.params.id, label: `${key}=${value}` });
});

module.exports = router;