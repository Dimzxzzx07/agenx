from dataclasses import dataclass
from typing import Dict, List, Optional
from datetime import datetime

@dataclass
class Task:
    id: str
    name: str
    type: str
    status: str
    pipeline_yaml: str = ''
    params: Dict[str, str] = None
    labels: Dict[str, str] = None
    dependencies: List[str] = None
    assigned_node: Optional[str] = None
    created_at: datetime = None
    started_at: datetime = None
    completed_at: datetime = None
    error_message: str = ''
    retry_count: int = 0
    max_retries: int = 3
    logs: List[str] = None

    def __post_init__(self):
        if self.params is None:
            self.params = {}
        if self.labels is None:
            self.labels = {}
        if self.dependencies is None:
            self.dependencies = []
        if self.logs is None:
            self.logs = []
        if self.created_at is None:
            self.created_at = datetime.utcnow()

@dataclass
class Node:
    id: str
    hostname: str
    ip: str
    port: int
    status: str
    labels: Dict[str, str] = None
    cpu_usage: float = 0.0
    memory_usage: float = 0.0
    disk_usage: float = 0.0
    current_tasks: int = 0
    max_tasks: int = 10
    last_heartbeat: datetime = None
    joined_at: datetime = None

    def __post_init__(self):
        if self.labels is None:
            self.labels = {}
        if self.last_heartbeat is None:
            self.last_heartbeat = datetime.utcnow()
        if self.joined_at is None:
            self.joined_at = datetime.utcnow()