function renderTopologyFull() {
    const container = document.getElementById('topology-full');
    if (!container) return;
    const width = container.clientWidth || 800;
    const height = container.clientHeight || 600;
    const svg = d3.select(container).html('').append('svg').attr('width', width).attr('height', height).style('background','#0a0e17');
    const nodes = [
        { id:'master', label:'Master', type:'master', x:width*0.5, y:60 },
        { id:'node1', label:'node-001', type:'worker', x:width*0.2, y:height*0.6 },
        { id:'node2', label:'node-002', type:'worker', x:width*0.5, y:height*0.75 },
        { id:'node3', label:'node-003', type:'worker', x:width*0.8, y:height*0.6 }
    ];
    const links = [
        { source:'master', target:'node1' }, { source:'master', target:'node2' }, { source:'master', target:'node3' },
        { source:'node1', target:'node2' }, { source:'node2', target:'node3' }
    ];
    svg.selectAll('.link').data(links).enter().append('line')
        .attr('x1', d => nodes.find(n=>n.id===d.source).x)
        .attr('y1', d => nodes.find(n=>n.id===d.source).y)
        .attr('x2', d => nodes.find(n=>n.id===d.target).x)
        .attr('y2', d => nodes.find(n=>n.id===d.target).y)
        .style('stroke','#1a2a3a').style('stroke-width',2);
    const nodeGroups = svg.selectAll('.node').data(nodes).enter().append('g')
        .attr('transform', d => `translate(${d.x},${d.y})`);
    nodeGroups.append('circle')
        .attr('r', d => d.type==='master'?30:24)
        .style('fill', d => d.type==='master'?'#7b2ffc':'#00d4ff')
        .style('stroke','#ffffff33').style('stroke-width',2);
    nodeGroups.append('text')
        .attr('y',4).style('fill','#fff').style('font-size','11px')
        .style('text-anchor','middle').style('font-weight','bold')
        .text(d => d.label);
    nodeGroups.append('text')
        .attr('y',20).style('fill','#6a8a9a').style('font-size','9px')
        .style('text-anchor','middle').text(d => d.type==='master'?'Master':'Worker');
}