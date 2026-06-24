import os
import json
import jwt
import datetime
from flask import Flask, request, jsonify, g
from flask_cors import CORS
from functools import wraps
import yaml
import requests
import threading
import time
from flask_socketio import SocketIO, emit

app = Flask(__name__)
app.config['SECRET_KEY'] = os.environ.get('SECRET_KEY', 'agenx-secret-key-2026')
CORS(app)
socketio = SocketIO(app, cors_allowed_origins="*")

USERS = {
    "admin": {"password": "admin123", "role": "admin"},
    "user": {"password": "user123", "role": "user"}
}

def generate_token(username, role):
    payload = {
        'username': username,
        'role': role,
        'exp': datetime.datetime.utcnow() + datetime.timedelta(hours=24)
    }
    return jwt.encode(payload, app.config['SECRET_KEY'], algorithm='HS256')

def token_required(f):
    @wraps(f)
    def decorated(*args, **kwargs):
        token = request.headers.get('Authorization')
        if not token:
            return jsonify({'error': 'Token required'}), 401
        try:
            token = token.split(' ')[1]
            data = jwt.decode(token, app.config['SECRET_KEY'], algorithms=['HS256'])
            g.user = data
        except:
            return jsonify({'error': 'Invalid token'}), 401
        return f(*args, **kwargs)
    return decorated

@app.route('/api/v1/auth/login', methods=['POST'])
def login():
    data = request.json
    username = data.get('username')
    password = data.get('password')
    if username in USERS and USERS[username]['password'] == password:
        token = generate_token(username, USERS[username]['role'])
        return jsonify({'token': token, 'username': username, 'role': USERS[username]['role']})
    return jsonify({'error': 'Invalid credentials'}), 401

@app.route('/api/v1/auth/verify', methods=['GET'])
@token_required
def verify():
    return jsonify({'valid': True, 'user': g.user})

@app.route('/api/v1/nodes', methods=['GET'])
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

@app.route('/api/v1/jobs', methods=['GET'])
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

@app.route('/api/v1/jobs', methods=['POST'])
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

@app.route('/api/v1/jobs/<job_id>/logs', methods=['GET'])
@token_required
def get_job_logs(job_id):
    try:
        resp = requests.get(f'http://127.0.0.1:8080/api/v1/jobs/{job_id}/logs', timeout=5)
        return jsonify(resp.json())
    except:
        return jsonify({'job_id': job_id, 'logs': ['[INFO] Job started', '[INFO] Processing', '[INFO] Completed']})

@app.route('/api/v1/jobs/<job_id>', methods=['DELETE'])
@token_required
def cancel_job(job_id):
    try:
        resp = requests.delete(f'http://127.0.0.1:8080/api/v1/jobs/{job_id}', timeout=5)
        return jsonify(resp.json())
    except:
        return jsonify({'status': 'cancelled'})

@app.route('/api/v1/jobs/<job_id>/retry', methods=['POST'])
@token_required
def retry_job(job_id):
    try:
        resp = requests.post(f'http://127.0.0.1:8080/api/v1/jobs/{job_id}/retry', timeout=5)
        return jsonify(resp.json())
    except:
        return jsonify({'status': 'retrying'})

@app.route('/api/v1/metrics', methods=['GET'])
@token_required
def get_metrics():
    try:
        resp = requests.get('http://127.0.0.1:8080/api/v1/metrics', timeout=5)
        return jsonify(resp.json())
    except:
        return jsonify({
            'total_cpu': 34.2,
            'total_memory': 46.9,
            'tasks_running': 9,
            'tasks_queued': 3,
            'throughput': 12.5
        })

@app.route('/api/v1/events', methods=['GET'])
@token_required
def get_events():
    try:
        resp = requests.get('http://127.0.0.1:8080/api/v1/events', timeout=5)
        return jsonify(resp.json())
    except:
        return jsonify([])

@app.route('/api/v1/nodes/join', methods=['POST'])
@token_required
def join_node():
    data = request.json
    node_id = data.get('node_id', 'node-' + str(int(time.time())))
    return jsonify({'status': 'ok', 'node_id': node_id, 'message': 'Node joined'})

@app.route('/api/v1/nodes/<node_id>/labels', methods=['PUT'])
@token_required
def label_node(node_id):
    data = request.json
    key = data.get('key')
    value = data.get('value')
    return jsonify({'status': 'ok', 'node_id': node_id, 'label': f'{key}={value}'})

@app.route('/api/v1/config/contexts', methods=['GET'])
@token_required
def get_contexts():
    return jsonify([
        {'name': 'production', 'cluster': 'prod-01', 'master': '10.0.0.1:8080'},
        {'name': 'staging', 'cluster': 'staging-01', 'master': '10.0.0.2:8080'}
    ])

@socketio.on('connect')
def handle_connect():
    print('Client connected')
    emit('connected', {'status': 'ok'})

@socketio.on('subscribe_events')
def handle_subscribe(data):
    print(f'Subscribed to events: {data}')
    emit('subscribed', {'status': 'ok'})

def event_emitter():
    while True:
        time.sleep(3)
        socketio.emit('event', {
            'type': 'metrics_update',
            'message': 'Cluster metrics updated',
            'timestamp': time.time()
        })

threading.Thread(target=event_emitter, daemon=True).start()

if __name__ == '__main__':
    socketio.run(app, host='0.0.0.0', port=5000, debug=False)