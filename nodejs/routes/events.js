const express = require('express');
const router = express.Router();
const auth = require('../middleware/auth');

router.get('/', auth, async (req, res) => {
    try {
        const resp = await fetch('http://127.0.0.1:8080/api/v1/events');
        const data = await resp.json();
        res.json(data);
    } catch {
        res.json([]);
    }
});

module.exports = router;