import os
import jwt
import datetime
from functools import wraps
from flask import request, jsonify, g

SECRET_KEY = os.environ.get('SECRET_KEY', 'agenx-secret-key-lmao')
USERS = {
    'admin': {'password': 'admin', 'role': '1'},
    'user': {'password': 'user', 'role': '1'}
}

def generate_token(username, role):
    payload = {
        'username': username,
        'role': role,
        'exp': datetime.datetime.utcnow() + datetime.timedelta(hours=24)
    }
    return jwt.encode(payload, SECRET_KEY, algorithm='HS256')

def token_required(f):
    @wraps(f)
    def decorated(*args, **kwargs):
        token = request.headers.get('Authorization')
        if not token:
            return jsonify({'error': 'Token required'}), 401
        try:
            token = token.split(' ')[1]
            data = jwt.decode(token, SECRET_KEY, algorithms=['HS256'])
            g.user = data
        except:
            return jsonify({'error': 'Invalid token'}), 401
        return f(*args, **kwargs)
    return decorated

def login_handler(username, password):
    if username in USERS and USERS[username]['password'] == password:
        return generate_token(username, USERS[username]['role'])
    return None