class Job {
    constructor({ id, name, type, status, pipeline_yaml, params, labels, dependencies, assigned_node, created_at, started_at, completed_at, error_message, retry_count, max_retries, logs }) {
        this.id = id || 'job-' + Date.now();
        this.name = name || 'untitled';
        this.type = type || 'custom';
        this.status = status || 'queued';
        this.pipeline_yaml = pipeline_yaml || '';
        this.params = params || {};
        this.labels = labels || {};
        this.dependencies = dependencies || [];
        this.assigned_node = assigned_node || null;
        this.created_at = created_at || new Date().toISOString();
        this.started_at = started_at || null;
        this.completed_at = completed_at || null;
        this.error_message = error_message || '';
        this.retry_count = retry_count || 0;
        this.max_retries = max_retries || 3;
        this.logs = logs || [];
    }
}
module.exports = Job;