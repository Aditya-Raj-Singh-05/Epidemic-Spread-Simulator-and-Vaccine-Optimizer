let network = null;
let graphData = { nodes: new vis.DataSet([]), edges: new vis.DataSet([]) };
let rawNodes = [];
let rawEdges = [];
let vaxData = null;

const COLOR_HEALTHY = { background: '#4ade80', border: '#22c55e', highlight: { background: '#86efac', border: '#4ade80' } };
const COLOR_INFECTED = { background: '#ef4444', border: '#b91c1c', highlight: { background: '#fca5a5', border: '#ef4444' } };
const COLOR_IMMUNE = { background: '#38bdf8', border: '#0284c7', highlight: { background: '#7dd3fc', border: '#38bdf8' } };

async function loadData() {
    document.getElementById('simulation-status').innerText = "Loading data...";
    try {
        const resG = await fetch('/api/graph');
        const g = await resG.json();
        if(g.error) throw new Error(g.error);
        
        const resV = await fetch('/api/vaccination');
        vaxData = await resV.json();
        
        rawNodes = g.nodes;
        rawEdges = g.edges;
        
        document.getElementById('stat-nodes').innerText = rawNodes.length;
        document.getElementById('stat-edges').innerText = rawEdges.length;
        document.getElementById('stat-strategy').innerText = vaxData.bestStrategy || 'None';
        
        drawGraph();
        document.getElementById('simulation-status').innerText = "Graph loaded successfully.";
    } catch(err) {
        document.getElementById('simulation-status').innerText = err.message;
    }
}

function drawGraph() {
    const container = document.getElementById('network-container');
    
    // Prepare vis nodes
    const visNodes = rawNodes.map(n => ({
        id: n.id,
        label: n.label,
        shape: 'dot',
        size: 10 + (n.degree || 0) * 1.5,
        color: COLOR_HEALTHY,
        shadow: { enabled: true, color: COLOR_HEALTHY.background, size: 8, x: 0, y: 0 },
        font: { color: '#ffffff', size: 10 }
    }));
    
    graphData.nodes.clear();
    graphData.nodes.add(visNodes);
    
    graphData.edges.clear();
    graphData.edges.add(rawEdges.map(e => ({ from: e.from, to: e.to, color: 'rgba(255,255,255,0.1)' })));
    
    const options = {
        physics: {
            forceAtlas2Based: {
                gravitationalConstant: -50,
                centralGravity: 0.01,
                springLength: 100,
                springConstant: 0.08
            },
            maxVelocity: 50,
            solver: 'forceAtlas2Based',
            timestep: 0.35,
            stabilization: { iterations: 150 }
        },
        interaction: { hover: true, tooltipDelay: 200 }
    };
    
    if(network) network.destroy();
    network = new vis.Network(container, graphData, options);
    
    network.on("click", function() {
        document.getElementById('insight-panel').classList.remove('visible');
    });
}

function resetGraph(vaxNodes = []) {
    const updates = rawNodes.map(n => {
        let col = COLOR_HEALTHY;
        if (vaxNodes && vaxNodes.includes(n.id)) {
            col = COLOR_IMMUNE;
        }
        return { 
            id: n.id, 
            color: col,
            size: 10 + (n.degree || 0) * 1.5,
            shadow: { enabled: true, color: col.background, size: 8, x: 0, y: 0 }
        };
    });
    graphData.nodes.update(updates);
    document.getElementById('simulation-status').innerText = vaxNodes.length > 0 ? "Graph reset with vaccines applied." : "Graph reset to susceptible.";
}

let isSimulating = false;

// Simple visual BFS simulation
async function simulateSpread(vaxNodes, strategyName) {
    if(isSimulating) return;
    isSimulating = true;
    document.getElementById('simulation-status').classList.add('simulating');
    
    resetGraph(vaxNodes);
    
    let nodesArray = graphData.nodes.get();
    let adjList = {};
    rawNodes.forEach(n => adjList[n.id] = []);
    rawEdges.forEach(e => {
        adjList[e.from].push(e.to);
        adjList[e.to].push(e.from);
    });

    // Find source (highest degree susceptible node for maximum impact)
    let sourceId = -1;
    let maxDeg = -1;
    for(let i=0; i<nodesArray.length; i++) {
        if(nodesArray[i].color.background === COLOR_HEALTHY.background) {
            let nInfo = rawNodes.find(x => x.id === nodesArray[i].id);
            if(nInfo && nInfo.degree > maxDeg) {
                maxDeg = nInfo.degree;
                sourceId = nodesArray[i].id;
            }
        }
    }
    
    if(sourceId === -1) {
        document.getElementById('simulation-status').innerText = "No susceptible nodes to infect.";
        isSimulating = false;
        return;
    }

    document.getElementById('simulation-status').innerText = `Simulating spread from Node ${sourceId} (${strategyName})...`;
    
    let queue = [sourceId];
    let visited = new Set([sourceId]);
    
    let nInfo = rawNodes.find(x => x.id === sourceId);
    graphData.nodes.update({ 
        id: sourceId, 
        color: COLOR_INFECTED, 
        size: (10 + (nInfo ? nInfo.degree : 0) * 1.5) * 1.5,
        shadow: { enabled: true, color: COLOR_INFECTED.background, size: 25, x: 0, y: 0 }
    });
    
    const beta = 0.6;
    let day = 0;
    
    while(queue.length > 0) {
        const delayMs = parseInt(document.getElementById('speed-slider').value) || 600;
        await new Promise(r => setTimeout(r, delayMs)); // Delay for visual animation
        let nextQueue = [];
        let newInfections = false;
        
        for(let u of queue) {
            for(let neighbor of adjList[u]) {
                if(!visited.has(neighbor)) {
                    let neighborNode = graphData.nodes.get(neighbor);
                    if(neighborNode.color.background === COLOR_HEALTHY.background) {
                        if(Math.random() <= beta) {
                            visited.add(neighbor);
                            nextQueue.push(neighbor);
                            let nInfo2 = rawNodes.find(x => x.id === neighbor);
                            graphData.nodes.update({ 
                                id: neighbor, 
                                color: COLOR_INFECTED, 
                                size: (10 + (nInfo2 ? nInfo2.degree : 0) * 1.5) * 1.5,
                                shadow: { enabled: true, color: COLOR_INFECTED.background, size: 25, x: 0, y: 0 }
                            });
                            newInfections = true;
                        }
                    }
                }
            }
        }
        
        // Shrink the nodes from previous queue slightly after they 'pop'
        let shrinkUpdates = queue.map(u => {
            let nInfo3 = rawNodes.find(x => x.id === u);
            return { 
                id: u, 
                size: 10 + (nInfo3 ? nInfo3.degree : 0) * 1.5,
                shadow: { enabled: true, color: COLOR_INFECTED.background, size: 15, x: 0, y: 0 }
            };
        });
        if(shrinkUpdates.length > 0) graphData.nodes.update(shrinkUpdates);

        queue = nextQueue;
        day++;
        if(newInfections) {
            document.getElementById('simulation-status').innerText = `Day ${day}: ${visited.size} infected.`;
        }
    }
    document.getElementById('simulation-status').classList.remove('simulating');
    document.getElementById('simulation-status').innerText = `[${strategyName}] Complete. Total infected: ${visited.size}.`;
    isSimulating = false;
    return visited.size;
}
const INSIGHTS = {
    'No Vaccine': {
        title: "Uncontrolled Spread",
        desc: "The virus spreads freely through the network via Breadth-First Search (BFS). Without intervention, the disease quickly reaches the majority of the population through dense hubs."
    },
    'Random': {
        title: "Random Vaccination",
        desc: "Selects K random healthy nodes to immunize.\n\nWhy it's rarely the best: It fails to recognize the graph's topology. It wastes precious vaccines on isolated nodes while leaving highly-connected 'super-spreader' hubs vulnerable, resulting in poor containment."
    },
    'Greedy': {
        title: "Greedy Strategy (Hub-Targeting)",
        desc: "Sorts all nodes by degree and vaccinates the K most connected hubs.\n\nWhy it's good but not always best: It fragments the network quickly by removing central bridges. However, it suffers from 'overlap'—if two hubs are adjacent, vaccinating both is redundant. It fails to find optimal global cuts."
    },
    'DP': {
        title: "Dynamic Programming (0/1 Knapsack)",
        desc: "Mathematically evaluates the optimal combination of nodes to maximize the sum of degrees under the budget K.\n\nWhy it's strong: It guarantees the highest possible total degree removed. But like Greedy, it ignores graph structure (whether those nodes actually separate components), making it mathematically optimal but topologically blind."
    },
    'Genetic Algorithm': {
        title: "Genetic Algorithm (Metaheuristic)",
        desc: "Evolves a population of vaccination combinations over generations using crossover, mutation, and elitism, testing actual infection outcomes via simulation.\n\nWhy it's often the best: It operates directly on the non-linear fitness landscape of the graph. It naturally discovers structural bottlenecks and cuts pathways that mathematical degree-counting misses."
    }
};

function showInsight(strategyName) {
    const panel = document.getElementById('insight-panel');
    const data = INSIGHTS[strategyName] || { title: strategyName, desc: '' };
    
    document.getElementById('insight-title').innerText = data.title;
    let text = data.desc;
    
    if (vaxData && strategyName === vaxData.bestStrategy || (strategyName === 'Genetic Algorithm' && vaxData.bestStrategy === 'GA') || (strategyName === 'Genetic Algorithm' && vaxData.bestStrategy === 'Genetic Algorithm')) {
        text += `\n\n🏆 PROVEN BEST: The C++ backend calculated that ${strategyName} resulted in the absolute minimum infections in this specific graph!`;
    }
    
    document.getElementById('insight-desc').innerText = text;
    panel.classList.add('visible');
}

async function simulateWithInsight(nodes, name) {
    showInsight(name);
    await simulateSpread(nodes, name);
}

async function autoCompare() {
    if(isSimulating || !vaxData) return;
    
    const strategies = [
        { name: 'No Vaccine', nodes: [] },
        { name: 'Random', nodes: vaxData.randNodes || [] },
        { name: 'Greedy', nodes: vaxData.greedyNodes || [] },
        { name: 'DP', nodes: vaxData.dpNodes || [] },
        { name: 'Genetic Algorithm', nodes: vaxData.gaNodes || [] },
    ];

    for(let s of strategies) {
        if (!s.nodes || (s.name !== 'No Vaccine' && s.nodes.length === 0)) continue;
        await simulateWithInsight(s.nodes, s.name);
        await new Promise(r => setTimeout(r, 2000));
    }
    
    document.getElementById('simulation-status').innerText = `Auto-Compare complete. Best was ${vaxData.bestStrategy}.`;
}

document.getElementById('btn-load').addEventListener('click', loadData);
document.getElementById('btn-reset').addEventListener('click', () => { if(!isSimulating) resetGraph([]); });
document.getElementById('btn-simulate-base').addEventListener('click', () => simulateWithInsight([], 'No Vaccine'));
document.getElementById('btn-sim-random').addEventListener('click', () => simulateWithInsight(vaxData.randNodes || [], 'Random'));
document.getElementById('btn-sim-greedy').addEventListener('click', () => simulateWithInsight(vaxData.greedyNodes || [], 'Greedy'));
document.getElementById('btn-sim-dp').addEventListener('click', () => simulateWithInsight(vaxData.dpNodes || [], 'DP'));
document.getElementById('btn-sim-ga').addEventListener('click', () => simulateWithInsight(vaxData.gaNodes || [], 'Genetic Algorithm'));
document.getElementById('btn-simulate-all').addEventListener('click', autoCompare);

// Auto load on start
loadData();
