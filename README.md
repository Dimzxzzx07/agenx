# AGENX - Distributed Edge-Compute & Task Orchestrator

<div align="center">
    <img src="https://img.shields.io/badge/Version-1.0.0-2563eb?style=for-the-badge&logo=cplusplus" alt="Version">
    <img src="https://img.shields.io/badge/License-MIT-green?style=for-the-badge&logo=open-source-initiative" alt="License">
    <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=for-the-badge&logo=c%2B%2B" alt="C++">
    <img src="https://img.shields.io/badge/Python-3.10-3776AB?style=for-the-badge&logo=python" alt="Python">
    <img src="https://img.shields.io/badge/Node.js-18%2B-339933?style=for-the-badge&logo=nodedotjs" alt="Node.js">
    <img src="https://img.shields.io/badge/WebSocket-Realtime-00d4ff?style=for-the-badge" alt="WebSocket">
</div>

<div align="center">
    <a href="https://t.me/Dimzxzzx07">
        <img src="https://img.shields.io/badge/Telegram-Dimzxzzx07-26A5E4?style=for-the-badge&logo=telegram&logoColor=white" alt="Telegram">
    </a>
    <a href="https://github.com/Dimzxzzx07">
        <img src="https://img.shields.io/badge/GitHub-Dimzxzzx07-181717?style=for-the-badge&logo=github&logoColor=white" alt="GitHub">
    </a>
</div>

---

## Table of Contents

- [What is AGENX?](#what-is-agenx)
- [Features](#features)
- [Installation](#installation)
- [Quick Start](#quick-start)
- [CLI Commands](#cli-commands)
- [Web Dashboard](#web-dashboard)
- [Configuration](#configuration)
- [API Reference](#api-reference)
- [Usage Examples](#usage-examples)
- [FAQ](#faq)
- [License](#license)

---

## What is AGENX?

**AGENX** is a high-performance distributed task orchestration engine that enables users to run image processing, data scraping, and AI inference tasks across multiple edge nodes with low latency. Built with C++ for core performance, with Python and Node.js for API management and monitoring.

---

## Features

| Category | Features |
|----------|----------|
| **Core Engine** | C++17, Multithreading, Shared Memory IPC, WebSocket Pub/Sub |
| **Task Orchestration** | Auto-scaling, Fault Tolerance, Load Balancing, Task Migration |
| **CLI Interface** | Full command-line with interactive mode, Tab completion, Real-time logs |
| **Web Dashboard** | Real-time topology map, Resource heatmap, Terminal emulator, Log streaming |
| **API Layer** | REST API (Python/Node.js), JWT Authentication, Socket.io events |
| **Monitoring** | Live metrics, Event streaming, Health checks, Resource monitoring |

---

## Installation

### Prerequisites

| Requirement | Minimum | Recommended |
|-------------|---------|-------------|
| C++ Compiler | GCC 9+ / Clang 10+ | GCC 11+ |
| CMake | 3.16 | 3.20+ |
| Node.js | 18.0.0 | 20.0.0+ |
| Python | 3.10 | 3.11+ |
| RAM | 512 MB | 1 GB+ |
| Disk Space | 100 MB | 500 MB+ |

### Build from Source

```bash
# Clone repository
git clone https://github.com/Dimzxzzx07/agenx.git
cd agenx

# Build
chmod +x scripts/build.sh
./scripts/build.sh

# Or manual build
mkdir build && cd build
cmake .. && make -j$(nproc)
```

Install Dependencies (Ubuntu/Debian)

```bash
sudo apt update
sudo apt install -y build-essential cmake libssl-dev libcurl4-openssl-dev \
                    libyaml-cpp-dev libgtest-dev libwebsocketpp-dev
```

---

Quick Start

Start the Server

```bash
./build/agenx-cli --server --port 8080 --ui-port 3000 --enable-web
```

Submit a Task

```bash
./build/agenx-cli job submit --file config/tasks/sample-pipeline.yaml
```

Check Node Status

```bash
./build/agenx-cli node status
```

Interactive Mode

```bash
./build/agenx-cli
```

---

CLI Commands

Node Management

Command Description
node status Show node health, CPU/RAM, and uptime
node join <master-ip> Join a new worker to master node
node label <node-id> <key=value> Label a node (e.g., gpu=true)

Job Management

Command Description
job submit --file config.yaml Submit a new job with YAML config
job logs <job-id> Stream logs from worker node in real-time
job list List queued, running, or failed jobs
job cancel <job-id> Force cancel a running job
job retry <job-id> Automatically retry a failed job

Monitoring

Command Description
top Live cluster resource usage (like Linux top)
inspect <type> <id> Detailed JSON/YAML output of job or node
event --watch Live event stream (node offline, job completed)

Configuration

Command Description
config set-context <name> Switch between cluster contexts
completion bash\|zsh Generate tab-completion scripts
version --verbose Show all version info (C++, API, OS)

---

Web Dashboard

Access the dashboard at http://localhost:3000 (or the port specified with --ui-port).

Dashboard Features

· Real-time Topology Map: Visualize task flow between nodes using D3.js
· Live Resource Heatmap: Grid showing node conditions (Green = Healthy, Red = Overload)
· Terminal Emulator: Run agenx-cli commands directly from browser via WebSocket
· Log Streaming Pipeline: Filter logs by severity (INFO, WARN, ERROR) with auto-scroll
· JWT Authentication: Secure token-based access control

---

Configuration

Cluster Configuration (config/cluster.yaml)

```yaml
cluster:
  name: "agenx-cluster"
  master_ip: "127.0.0.1"
  master_port: 8080
  heartbeat_interval: 5

node:
  hostname: "localhost"
  ip: "127.0.0.1"
  port: 9090
  max_tasks: 10
  labels:
    region: "asia"
    tier: "edge"

autoscaling:
  enabled: true
  min_nodes: 1
  max_nodes: 10
  cpu_threshold: 70.0
  memory_threshold: 80.0
  scale_up_cooldown: 60
  scale_down_cooldown: 120
  check_interval: 10

fault_tolerance:
  enabled: true
  strategy: "migrate"
  health_check_interval: 3

scheduler:
  strategy: "round_robin"
  task_timeout: 3600

websocket:
  enabled: true
  port: 8081

shared_memory:
  enabled: true
  name: "agenx_shm"
  size: 104857600
```

Task Pipeline (config/tasks/sample-pipeline.yaml)

```yaml
name: "image-processing-pipeline"
type: "image_processing"
max_retries: 3
labels:
  gpu: "true"
  priority: "high"

params:
  input_path: "/data/images"
  output_path: "/data/output"
  format: "jpeg"
  quality: "85"
  resize: "1024x1024"

dependencies: []

stages:
  - name: "load"
    type: "read"
    config:
      batch_size: 100
  - name: "process"
    type: "transform"
    config:
      operations: ["resize", "compress", "watermark"]
  - name: "save"
    type: "write"
    config:
      format: "jpeg"
      compression: "85"
```

---

API Reference

Authentication

Endpoint Method Description
/api/v1/auth/login POST Get JWT token

Nodes

Endpoint Method Description
/api/v1/nodes GET List all nodes
/api/v1/nodes/join POST Join a new node
/api/v1/nodes/:id/labels PUT Label a node

Jobs

Endpoint Method Description
/api/v1/jobs GET List jobs
/api/v1/jobs POST Submit a job
/api/v1/jobs/:id/logs GET Get job logs
/api/v1/jobs/:id DELETE Cancel a job
/api/v1/jobs/:id/retry POST Retry a job

Monitoring

Endpoint Method Description
/api/v1/metrics GET Get cluster metrics
/api/v1/events GET Get event stream

---

Usage Examples

Basic Task Submission

```bash
./build/agenx-cli job submit --file config/tasks/sample-pipeline.yaml
```

Monitor Cluster in Real-time

```bash
./build/agenx-cli top
```

Watch Event Stream

```bash
./build/agenx-cli event --watch
```

Switch Between Clusters

```bash
./build/agenx-cli config set-context production
./build/agenx-cli config set-context staging
```

Programmatic API Usage (Python)

```python
import requests

# Login
resp = requests.post('http://localhost:5000/api/v1/auth/login', 
                     json={'username': 'admin', 'password': 'admin123'})
token = resp.json()['token']

# Submit job
headers = {'Authorization': f'Bearer {token}'}
data = {
    'name': 'my-job',
    'type': 'image_processing',
    'params': {'input': '/data/images'}
}
resp = requests.post('http://localhost:5000/api/v1/jobs', 
                     headers=headers, json=data)
print(resp.json())
```

Programmatic API Usage (Node.js)

```javascript
const fetch = require('node-fetch');

// Login
const login = await fetch('http://localhost:3000/api/v1/auth/login', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ username: 'admin', password: 'admin123' })
});
const { token } = await login.json();

// Get nodes
const nodes = await fetch('http://localhost:3000/api/v1/nodes', {
    headers: { 'Authorization': `Bearer ${token}` }
});
console.log(await nodes.json());
```

---

FAQ

Q1: What task types are supported?

Answer: AGENX supports:

· Image Processing (resize, compress, watermark)
· Data Scraping (web crawling, API fetching)
· AI Inference (model inference, batch processing)
· Custom tasks (defined in YAML pipeline)

Q2: How does auto-scaling work?

Answer: Auto-scaling monitors CPU and memory usage across the cluster. When thresholds are exceeded, new worker nodes are automatically spawned. When load decreases, excess nodes are terminated.

Q3: What happens if a node fails?

Answer: Fault tolerance detects node failures and automatically migrates running tasks to other healthy nodes. Tasks are retried up to the configured maximum retry count.

Q4: How is inter-node communication handled?

Answer: Nodes communicate via:

· HTTP REST API for management
· WebSocket for real-time events
· Shared Memory for sub-millisecond data exchange

Q5: Can I run AGENX on resource-constrained devices?

Answer: Yes. AGENX is designed for edge computing. Minimum requirements are 512MB RAM and 100MB disk space. The auto-scaling feature can manage resource allocation dynamically.

Q6: Is JWT authentication mandatory?

Answer: Yes, even for local-only deployments. This ensures security and prepares for production deployments on public networks.

Q7: How do I add custom task types?

Answer: Custom tasks can be defined in YAML pipeline files using the custom type. Add your own processing logic by extending the worker implementation.

---

License

MIT License

Copyright (c) 2026 Dimzxzzx07

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

---

<div align="center">
    <strong>Powered By Dimzxzzx07</strong>
    <br>
    <br>
    <a href="https://t.me/Dimzxzzx07">
        <img src="https://img.shields.io/badge/Telegram-Contact-26A5E4?style=for-the-badge&logo=telegram" alt="Telegram">
    </a>
    <a href="https://github.com/Dimzxzzx07">
        <img src="https://img.shields.io/badge/GitHub-Follow-181717?style=for-the-badge&logo=github" alt="GitHub">
    </a>
    <br>
    <br>
    <small>Copyright © 2026 Dimzxzzx07. All rights reserved.</small>
</div>