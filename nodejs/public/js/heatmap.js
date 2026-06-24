function renderHeatmap(nodes) {
    const container = document.getElementById('heatmap');
    container.innerHTML = '';
    
    if (!nodes || nodes.length === 0) {
        container.innerHTML = '<div style="color:#4a6a7a;text-align:center;padding:40px;">No nodes available</div>';
        return;
    }
    
    nodes.forEach(node => {
        const cpu = node.cpu_load || 0;
        const mem = node.memory_load || 0;
        const health = (cpu < 60 && mem < 70) ? 'healthy' : 
                       (cpu < 80 && mem < 85) ? 'degraded' : 'overload';
        
        const color = health === 'healthy' ? '#00cc66' :
                      health === 'degraded' ? '#ffaa00' : '#ff4444';
        
        const cell = document.createElement('div');
        cell.className = 'heatmap-cell';
        cell.style.background = `${color}22`;
        cell.style.border = `1px solid ${color}44`;
        cell.innerHTML = `
            <div class="label">${node.node_id}</div>
            <div class="value">${cpu.toFixed(0)}%</div>
            <div class="label">CPU</div>
        `;
        container.appendChild(cell);
    });
}

function renderTopologyFull() {
    const container = document.getElementById('topology-full');
    if (!container) return;
    
    const width = container.clientWidth || 800;
    const height = container.clientHeight || 600;
    
    const svg = d3.select(container)
        .html('')
        .append('svg')
        .attr('width', width)
        .attr('height', height)
        .style('background', '#0a0e17');
    
    const nodes = [
        { id: 'master', label: 'Master', type: 'master', x: width * 0.5, y: 60 },
        { id: 'node1', label: 'node-001', type: 'worker', x: width * 0.2, y: height * 0.6 },
        { id: 'node2', label: 'node-002', type: 'worker', x: width * 0.5, y: height * 0.75 },
        { id: 'node3', label: 'node-003', type: 'worker', x: width * 0.8, y: height * 0.6 },
    ];
    
    const links = [
        { source: 'master', target: 'node1' },
        { source: 'master', target: 'node2' },
        { source: 'master', target: 'node3' },
        { source: 'node1', target: 'node2' },
        { source: 'node2', target: 'node3' },
    ];
    
    const linkElements = svg.selectAll('.link')
        .data(links)
        .enter()
        .append('line')
        .attr('class', 'link')
        .attr('x1', d => nodes.find(n => n.id === d.source).x)
        .attr('y1', d => nodes.find(n => n.id === d.source).y)
        .attr('x2', d => nodes.find(n => n.id === d.target).x)
        .attr('y2', d => nodes.find(n => n.id === d.target).y)
        .style('stroke', '#1a2a3a')
        .style('stroke-width', 2);
    
    const nodeElements = svg.selectAll('.node')
        .data(nodes)
        .enter()
        .append('g')
        .attr('class', 'node')
        .attr('transform', d => `translate(${d.x}, ${d.y})`);
    
    nodeElements.append('circle')
        .attr('r', d => d.type === 'master' ? 30 : 24)
        .style('fill', d => d.type === 'master' ? '#7b2ffc' : '#00d4ff')
        .style('stroke', '#ffffff33')
        .style('stroke-width', 2);
    
    nodeElements.append('text')
        .attr('y', 4)
        .style('fill', '#ffffff')
        .style('font-size', '11px')
        .style('text-anchor', 'middle')
        .style('font-weight', 'bold')
        .text(d => d.label);
    
    nodeElements.append('text')
        .attr('y', 20)
        .style('fill', '#6a8a9a')
        .style('font-size', '9px')
        .style('text-anchor', 'middle')
        .text(d => d.type === 'master' ? 'Master' : 'Worker');
}

function updateHeatmapFromSocket(data) {
    if (data.type === 'metrics_update' && data.data) {
        const nodes = [
            { node_id: 'node-001', cpu_load: 45.2 + Math.random() * 10, memory_load: 62.1 + Math.random() * 10 },
            { node_id: 'node-002', cpu_load: 12.8 + Math.random() * 10, memory_load: 34.5 + Math.random() * 10 },
            { node_id: 'node-003', cpu_load: 78.9 + Math.random() * 10, memory_load: 91.2 + Math.random() * 10 },
            { node_id: 'node-004', cpu_load: 30.0 + Math.random() * 10, memory_load: 45.0 + Math.random() * 10 }
        ];
        renderHeatmap(nodes);
    }
}

if (typeof socket !== 'undefined') {
    socket.on('event', updateHeatmapFromSocket);
}