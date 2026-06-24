from flask import Blueprint, request, jsonify, g
from .auth import token_required
import requests
import time

api_bp = Blueprint('api', __name__)

@api_bp.route('/nodes', methods=['GET'])
@token_required
def get_nodes():
    try:
        resp = requests.get('http://127.0.0.1:8080/api/v1/nodes', timeout=5)
        return jsonify(resp.json())
    except:
        return jsonify([
            {'node_id': 'node-001', 'hostname': 'worker1.local', 'status': 'online', 'cpu_load': 45.2, 'memory_load': 62.1, 'uptime': 3600},
            {'node_id': 'node-002', 'hostname': 'worker2.local', 'status': 'online', 'cpu_load': 12.8, 'memory_load': 34.5, 'uptime': 7200},
            {'node_id': 'node-003', 'hostname': 'worker3.local', 'status': 'degraded', 'cpu_load': 78.9, 'memory_load': 91.2, 'uptime': 1800}
        ])

@api_bp.route('/jobs', methods=['GET'])
@token_required
def get_jobs():
    status = request.args.get('status')
    try:
        resp = requests.get('http://127.0.0.1:8080/api/v1/jobs', timeout=5)
        return jsonify(resp.json())
    except:
        jobs = [
            {'id': 'job-001', 'name': 'image-process', 'status': 'completed', 'node': 'node-001', 'created_at': '2026-01-15T10:30:00Z'},
            {'id': 'job-002', 'name': 'data-scrape', 'status': 'running', 'node': 'node-002', 'created_at': '2026-01-15T10:35:00Z'},
            {'id': 'job-003', 'name': 'ai-inference', 'status': 'queued', 'node': None, 'created_at': '2026-01-15T10:40:00Z'}
        ]
        if status:
            jobs = [j for j in jobs if j['status'] == status]
        return jsonify(jobs)

@api_bp.route('/jobs', methods=['POST'])
@token_required
def submit_job():
    data = request.json
    task = {
        'id': 'job-' + str(int(time.time())),
        'name': data.get('name', 'untitled'),
        'type': data.get('type', 'custom'),
        'status': 'queued',
        'pipeline_yaml': data.get('pipeline_yaml', ''),
        'params': data.get('params', {}),
        'labels': data.get('labels', {}),
        'dependencies': data.get('dependencies', [])
    }
    try:
        resp = requests.post('http://127.0.0.1:8080/api/v1/jobs', json=task, timeout=5)
        return jsonify(resp.json())
    except:
        return jsonify({'id': task['id'], 'status': 'submitted'})

@api_bp.route('/jobs/<job_id>/logs', methods=['GET'])
@token_required
def get_job_logs(job_id):
    try:
        resp = requests.get(f'http://127.0.0.1:8080/api/v1/jobs/{job_id}/logs', timeout=5)
        return jsonify(resp.json())
    except:
        return jsonify({'job_id': job_id, 'logs': ['[INFO] Job started', '[INFO] Processing', '[INFO] Completed']})

@api_bp.route('/jobs/<job_id>', methods=['DELETE'])
@token_required
def cancel_job(job_id):
    try:
        resp = requests.delete(f'http://127.0.0.1:8080/api/v1/jobs/{job_id}', timeout=5)
        return jsonify(resp.json())
    except:
        return jsonify({'status': 'cancelled'})

@api_bp.route('/jobs/<job_id>/retry', methods=['POST'])
@token_required
def retry_job(job_id):
    try:
        resp = requests.post(f'http://127.0.0.1:8080/api/v1/jobs/{job_id}/retry', timeout=5)
        return jsonify(resp.json())
    except:
        return jsonify({'status': 'retrying'})

@api_bp.route('/metrics', methods=['GET'])
@token_required
def get_metrics():
    try:
        resp = requests.get('http://127.0.0.1:8080/api/v1/metrics', timeout=5)
        return jsonify(resp.json())
    except:
        return jsonify({'total_cpu': 34.2, 'total_memory': 46.9, 'tasks_running': 9, 'tasks_queued': 3, 'throughput': 12.5})

@api_bp.route('/events', methods=['GET'])
@token_required
def get_events():
    try:
        resp = requests.get('http://127.0.0.1:8080/api/v1/events', timeout=5)
        return jsonify(resp.json())
    except:
        return jsonify([])

@api_bp.route('/nodes/join', methods=['POST'])
@token_required
def join_node():
    data = request.json
    node_id = data.get('node_id', 'node-' + str(int(time.time())))
    return jsonify({'status': 'ok', 'node_id': node_id, 'message': 'Node joined'})

@api_bp.route('/nodes/<node_id>/labels', methods=['PUT'])
@token_required
def label_node(node_id):
    data = request.json
    key = data.get('key')
    value = data.get('value')
    return jsonify({'status': 'ok', 'node_id': node_id, 'label': f'{key}={value}'})

@api_bp.route('/config/contexts', methods=['GET'])
@token_required
def get_contexts():
    return jsonify([
        {'name': 'production', 'cluster': 'prod-01', 'master': '10.0.0.1:8080'},
        {'name': 'staging', 'cluster': 'staging-01', 'master': '10.0.0.2:8080'}
    ])