const jwt = require('jsonwebtoken');
const SECRET_KEY = process.env.SECRET_KEY || 'agenx-secret-key-lmao';

module.exports = function auth(req, res, next) {
    const token = req.headers.authorization;
    if (!token) return res.status(401).json({ error: 'Token required' });
    try {
        const decoded = jwt.verify(token.split(' ')[1], SECRET_KEY);
        req.user = decoded;
        next();
    } catch {
        res.status(401).json({ error: 'Invalid token' });
    }
};