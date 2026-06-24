function renderTopologyFull() {
    const container = document.getElementById('topology-full');
    if (!container) return;
    
    const width = container.clientWidth || 800;
    const height = container.clientHeight || 600;
    
    container.innerHTML = '';
    
    const svg = d3.select(container)
        .append('svg')
        .attr('width', width)
        .attr('height', height)
        .style('background', '#0a0e17')
        .style('border-radius', '8px');
    
    const nodes = [
        { id: 'master', label: 'Master', type: 'master', x: width * 0.5, y: 60 },
        { id: 'node1', label: 'node-001', type: 'worker', x: width * 0.2, y: height * 0.6 },
        { id: 'node2', label: 'node-002', type: 'worker', x: width * 0.5, y: height * 0.75 },
        { id: 'node3', label: 'node-003', type: 'worker', x: width * 0.8, y: height * 0.6 },
        { id: 'node4', label: 'node-004', type: 'worker', x: width * 0.35, y: height * 0.85 },
    ];
    
    const links = [
        { source: 'master', target: 'node1' },
        { source: 'master', target: 'node2' },
        { source: 'master', target: 'node3' },
        { source: 'node1', target: 'node2' },
        { source: 'node2', target: 'node3' },
        { source: 'node1', target: 'node4' },
        { source: 'node2', target: 'node4' },
    ];
    
    svg.selectAll('.link')
        .data(links)
        .enter()
        .append('line')
        .attr('class', 'link')
        .attr('x1', d => nodes.find(n => n.id === d.source).x)
        .attr('y1', d => nodes.find(n => n.id === d.source).y)
        .attr('x2', d => nodes.find(n => n.id === d.target).x)
        .attr('y2', d => nodes.find(n => n.id === d.target).y)
        .style('stroke', '#1a2a3a')
        .style('stroke-width', 2)
        .style('stroke-dasharray', d => d.source === 'master' ? 'none' : '4,4')
        .style('opacity', 0.6);
    
    const nodeGroups = svg.selectAll('.node')
        .data(nodes)
        .enter()
        .append('g')
        .attr('class', 'node')
        .attr('transform', d => `translate(${d.x}, ${d.y})`);
    
    nodeGroups.append('circle')
        .attr('r', d => d.type === 'master' ? 32 : 24)
        .style('fill', d => {
            if (d.type === 'master') return '#7b2ffc';
            if (d.id === 'node3') return '#ff4444';
            if (d.id === 'node4') return '#ffaa00';
            return '#00d4ff';
        })
        .style('stroke', '#ffffff33')
        .style('stroke-width', 2)
        .style('cursor', 'pointer')
        .on('mouseover', function() {
            d3.select(this).style('stroke', '#ffffff88').style('stroke-width', 3);
        })
        .on('mouseout', function() {
            d3.select(this).style('stroke', '#ffffff33').style('stroke-width', 2);
        })
        .on('click', function(event, d) {
            alert(`Node: ${d.label}\nType: ${d.type}\nStatus: ${d.id === 'node3' ? 'Overload' : d.id === 'node4' ? 'Degraded' : 'Online'}`);
        });
    
    nodeGroups.append('text')
        .attr('y', 4)
        .style('fill', '#ffffff')
        .style('font-size', '11px')
        .style('text-anchor', 'middle')
        .style('font-weight', 'bold')
        .style('pointer-events', 'none')
        .text(d => d.label);
    
    nodeGroups.append('text')
        .attr('y', 20)
        .style('fill', '#6a8a9a')
        .style('font-size', '9px')
        .style('text-anchor', 'middle')
        .style('pointer-events', 'none')
        .text(d => d.type === 'master' ? 'Master' : 'Worker');
    
    svg.selectAll('.master-pulse')
        .data(nodes.filter(d => d.type === 'master'))
        .enter()
        .append('circle')
        .attr('class', 'master-pulse')
        .attr('cx', d => d.x)
        .attr('cy', d => d.y)
        .attr('r', 38)
        .style('fill', 'none')
        .style('stroke', '#7b2ffc')
        .style('stroke-width', 2)
        .style('opacity', 0.4)
        .style('animation', 'pulse 2s infinite');
    
    if (!document.getElementById('topology-animation-style')) {
        const style = document.createElement('style');
        style.id = 'topology-animation-style';
        style.textContent = `
            @keyframes pulse {
                0% { r: 38; opacity: 0.4; }
                50% { r: 48; opacity: 0.1; }
                100% { r: 38; opacity: 0.4; }
            }
        `;
        document.head.appendChild(style);
    }
    
    const legend = svg.append('g')
        .attr('transform', `translate(${width - 160}, 20)`);
    
    const legendData = [
        { color: '#7b2ffc', label: 'Master' },
        { color: '#00d4ff', label: 'Worker (Online)' },
        { color: '#ffaa00', label: 'Worker (Degraded)' },
        { color: '#ff4444', label: 'Worker (Overload)' },
    ];
    
    legendData.forEach((item, i) => {
        const y = i * 22;
        legend.append('circle')
            .attr('cx', 10)
            .attr('cy', y + 8)
            .attr('r', 6)
            .style('fill', item.color);
        legend.append('text')
            .attr('x', 24)
            .attr('y', y + 12)
            .style('fill', '#8a9aaa')
            .style('font-size', '11px')
            .text(item.label);
    });
}

document.addEventListener('DOMContentLoaded', function() {
    const topologyView = document.getElementById('view-topology');
    if (topologyView && topologyView.classList.contains('active')) {
        setTimeout(renderTopologyFull, 100);
    }
    
    document.querySelector('[data-view="topology"]')?.addEventListener('click', function() {
        setTimeout(renderTopologyFull, 200);
    });
});

let resizeTimer;
window.addEventListener('resize', function() {
    clearTimeout(resizeTimer);
    resizeTimer = setTimeout(() => {
        const topologyView = document.getElementById('view-topology');
        if (topologyView && topologyView.classList.contains('active')) {
            renderTopologyFull();
        }
    }, 300);
});