const express = require('express');
const fs = require('fs');
const path = require('path');
const cors = require('cors');

const app = express();
app.use(cors());
app.use(express.static('public'));

app.get('/api/graph', (req, res) => {
    try {
        const data = fs.readFileSync(path.join(__dirname, 'graph_state.txt'), 'utf8');
        const lines = data.split('\n');
        let nodesCount = 0;
        let edgesCount = 0;
        const nodes = [];
        const edges = [];
        
        let mode = '';
        for (let line of lines) {
            line = line.trim();
            if (!line) continue;
            if (line.startsWith('NODES:')) { 
                nodesCount = parseInt(line.split(' ')[1]); 
                for (let i=0; i<nodesCount; i++) nodes.push({ id: i, label: `${i}` });
            }
            else if (line.startsWith('EDGES:')) { edgesCount = parseInt(line.split(' ')[1]); }
            else if (line === 'ADJ:') { mode = 'ADJ'; }
            else if (line === 'STATUS:') { mode = 'STATUS'; }
            else {
                if (mode === 'ADJ') {
                    const parts = line.split(' ').filter(x => x);
                    const u = parseInt(parts[0]);
                    for (let i = 1; i < parts.length; i++) {
                        const v = parseInt(parts[i]);
                        if (u < v) edges.push({ from: u, to: v });
                    }
                } else if (mode === 'STATUS') {
                    const parts = line.split(' ').filter(x => x);
                    const u = parseInt(parts[0]);
                    const status = parts[1];
                    if (nodes[u]) nodes[u].status = status;
                }
            }
        }
        
        const degrees = {};
        edges.forEach(e => {
            degrees[e.from] = (degrees[e.from] || 0) + 1;
            degrees[e.to] = (degrees[e.to] || 0) + 1;
        });
        nodes.forEach(n => n.degree = degrees[n.id] || 0);

        res.json({ nodes, edges });
    } catch (e) {
        res.status(500).json({ error: 'Graph not found. Run Part 1 first.' });
    }
});

app.get('/api/vaccination', (req, res) => {
    try {
        const data = fs.readFileSync(path.join(__dirname, 'vaccination_result.txt'), 'utf8');
        const result = {};
        const lines = data.split('\n');
        for (let line of lines) {
            line = line.trim();
            if (line.startsWith('BUDGET:')) result.budget = parseInt(line.split(' ')[1]);
            else if (line.startsWith('BEST_VACCINATED_NODES:')) {
                const parts = line.split(':');
                result.bestNodes = parts[1] ? parts[1].trim().split(' ').filter(x => x).map(Number) : [];
            }
            else if (line.startsWith('BEST_STRATEGY:')) result.bestStrategy = line.split(':')[1].trim();
            else if (line.startsWith('STRATEGY_RANDOM_NODES:')) result.randNodes = line.substring(line.indexOf(':')+1).trim().split(' ').filter(x=>x).map(Number);
            else if (line.startsWith('STRATEGY_GREEDY_NODES:')) result.greedyNodes = line.substring(line.indexOf(':')+1).trim().split(' ').filter(x=>x).map(Number);
            else if (line.startsWith('STRATEGY_DP_NODES:')) result.dpNodes = line.substring(line.indexOf(':')+1).trim().split(' ').filter(x=>x).map(Number);
            else if (line.startsWith('STRATEGY_GA_NODES:')) result.gaNodes = line.substring(line.indexOf(':')+1).trim().split(' ').filter(x=>x).map(Number);
        }
        res.json(result);
    } catch (e) {
        res.json({ error: 'Vaccination results not found. Run Part 2 first.', bestNodes: [] });
    }
});

app.listen(3000, () => console.log('Server running on http://localhost:3000'));
