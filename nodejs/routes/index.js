const express = require('express');
const router = express.Router();
router.use('/jobs', require('./jobs'));
router.use('/nodes', require('./nodes'));
router.use('/events', require('./events'));
module.exports = router;