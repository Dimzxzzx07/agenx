class Node {
    constructor({ id, hostname, ip, port, status, labels, cpu_usage, memory_usage, disk_usage, current_tasks, max_tasks, last_heartbeat, joined_at }) {
        this.id = id || 'node-' + Date.now();
        this.hostname = hostname || 'localhost';
        this.ip = ip || '127.0.0.1';
        this.port = port || 9090;
        this.status = status || 'online';
        this.labels = labels || {};
        this.cpu_usage = cpu_usage || 0;
        this.memory_usage = memory_usage || 0;
        this.disk_usage = disk_usage || 0;
        this.current_tasks = current_tasks || 0;
        this.max_tasks = max_tasks || 10;
        this.last_heartbeat = last_heartbeat || new Date();
        this.joined_at = joined_at || new Date();
    }
}
module.exports = Node;