function renderHeatmap(nodes) {
    const container = document.getElementById('heatmap');
    container.innerHTML = '';
    if (!nodes || nodes.length === 0) { container.innerHTML = '<div style="color:#4a6a7a;text-align:center;padding:40px;">No nodes available</div>'; return; }
    nodes.forEach(node => {
        const cpu = node.cpu_load || 0;
        const health = cpu < 60 ? 'healthy' : cpu < 80 ? 'degraded' : 'overload';
        const color = health === 'healthy' ? '#00cc66' : health === 'degraded' ? '#ffaa00' : '#ff4444';
        const cell = document.createElement('div');
        cell.className = 'heatmap-cell';
        cell.style.background = `${color}22`;
        cell.style.border = `1px solid ${color}44`;
        cell.innerHTML = `<div class="label">${node.node_id}</div><div class="value">${cpu.toFixed(0)}%</div><div class="label">CPU</div>`;
        container.appendChild(cell);
    });
}