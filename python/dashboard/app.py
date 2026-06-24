from flask import Flask, send_from_directory
from flask_cors import CORS
from flask_socketio import SocketIO
import threading
import time
from api.routes import api_bp
from api.auth import login_handler

app = Flask(__name__, static_folder='static', static_url_path='/static')
app.config['SECRET_KEY'] = 'agenx-secret-key-lmao'
CORS(app)
socketio = SocketIO(app, cors_allowed_origins="*")

app.register_blueprint(api_bp, url_prefix='/api/v1')

@app.route('/')
def index():
    return send_from_directory('static', 'index.html')

@app.route('/api/v1/auth/login', methods=['POST'])
def login():
    from flask import request, jsonify
    data = request.json
    token = login_handler(data.get('username'), data.get('password'))
    if token:
        return jsonify({'token': token, 'username': data['username'], 'role': 'admin'})
    return jsonify({'error': 'Invalid credentials'}), 401

@socketio.on('connect')
def handle_connect():
    print('Client connected')
    emit('connected', {'status': 'ok'})

@socketio.on('subscribe_events')
def handle_subscribe(data):
    print('Subscribed to events')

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