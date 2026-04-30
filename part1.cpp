#include <iostream>
#include <vector>
#include <string>
#include <queue>
#include <stack>
#include <unordered_map>
#include <set>
#include <random>
#include <chrono>
#include <iomanip>
#include <fstream>
#include <algorithm>
#include <limits>

using namespace std;
using namespace std::chrono;

// Struct for Node
struct Node {
    int id;
    string status; // "Healthy", "Infected", "Immune"
    int degree;
};

// Graph Class
class Graph {
private:
    int N; // Number of nodes
    vector<Node> nodes;
    vector<vector<int>> adjList; // Adjacency list

public:
    // Time Complexity: O(N)
    // Space Complexity: O(N)
    Graph(int n) : N(n) {
        nodes.resize(N);
        adjList.resize(N);
        for (int i = 0; i < N; ++i) {
            nodes[i] = {i, "Healthy", 0};
        }
    }

    // Time Complexity: O(1)
    // Space Complexity: O(1)
    void addEdge(int u, int v) {
        if (u < 0 || u >= N || v < 0 || v >= N || u == v) return;
        adjList[u].push_back(v);
        adjList[v].push_back(u);
        nodes[u].degree++;
        nodes[v].degree++;
    }

    // Time Complexity: O(1)
    // Space Complexity: O(1)
    const vector<int>& getNeighbors(int u) const {
        return adjList[u];
    }

    // Time Complexity: O(1)
    // Space Complexity: O(1)
    int getDegree(int u) const {
        if (u < 0 || u >= N) return 0;
        return nodes[u].degree;
    }

    // Time Complexity: O(N + E)
    // Space Complexity: O(1)
    void printGraph() const {
        cout << "Graph Information:\n";
        cout << "Nodes: " << N << "\n";
        int E = 0;
        for (int i = 0; i < N; ++i) {
            E += adjList[i].size();
        }
        cout << "Edges: " << E / 2 << "\n";
        
        cout << "Adjacency List (first 10 nodes for brevity):\n";
        int limit = min(N, 10);
        for (int i = 0; i < limit; ++i) {
            cout << i << " [" << nodes[i].status << "]: ";
            for (int neighbor : adjList[i]) {
                cout << neighbor << " ";
            }
            cout << "\n";
        }
        if (N > 10) cout << "...\n";
    }

    int getNumNodes() const { return N; }
    
    // For resetting simulation state
    // Time Complexity: O(N)
    // Space Complexity: O(1)
    void resetNodes() {
        for (int i = 0; i < N; ++i) {
            nodes[i].status = "Healthy";
        }
    }

    // Set node status
    void setNodeStatus(int u, const string& status) {
        if (u >= 0 && u < N) {
            nodes[u].status = status;
        }
    }

    // Save state to file
    // Time Complexity: O(N + E)
    // Space Complexity: O(1)
    void saveToFile(const string& filename) const {
        ofstream outFile(filename);
        if (!outFile.is_open()) {
            cerr << "Failed to open file " << filename << "\n";
            return;
        }
        int E = 0;
        for (int i = 0; i < N; ++i) {
            E += adjList[i].size();
        }
        E /= 2;

        outFile << "NODES: " << N << "\n";
        outFile << "EDGES: " << E << "\n";
        
        outFile << "ADJ:\n";
        for (int i = 0; i < N; ++i) {
            outFile << i << " ";
            for (int neighbor : adjList[i]) {
                outFile << neighbor << " ";
            }
            outFile << "\n";
        }
        
        outFile << "STATUS:\n";
        for (int i = 0; i < N; ++i) {
            outFile << i << " " << nodes[i].status << "\n";
        }
        outFile.close();
        cout << "Graph state saved to " << filename << "\n";
    }

    // Generate random Erdos-Renyi Graph
    // Time Complexity: O(N^2)
    // Space Complexity: O(N + E)
    static Graph generateRandomGraph(int N, double p, unsigned int seed) {
        Graph g(N);
        mt19937 gen(seed);
        uniform_real_distribution<> dis(0.0, 1.0);

        for (int i = 0; i < N; ++i) {
            for (int j = i + 1; j < N; ++j) {
                if (dis(gen) <= p) {
                    g.addEdge(i, j);
                }
            }
        }
        return g;
    }
};

struct SimulationResult {
    int totalInfected;
    int daysToPeak;
    int maxSingleDaySpread;
    long long timeComplexityNodesVisited;
    long long timeComplexityEdgesExplored;
    int maxSpaceUsed;
    double clockTimeMs;
};

// Global RNG
mt19937 rng(random_device{}());

// Simulate BFS Epidemic Spread
// Time Complexity: O(V + E) in the worst case
// Space Complexity: O(V) for queue, visited array, and infection days
SimulationResult simulateBFS(Graph& graph, int source, double beta) {
    SimulationResult result = {0, 0, 0, 0, 0, 0, 0.0};
    int N = graph.getNumNodes();
    
    if (source < 0 || source >= N) {
        cerr << "Invalid source node.\n";
        return result;
    }

    graph.resetNodes();
    auto start_time = high_resolution_clock::now();

    queue<int> q;
    vector<bool> visited(N, false);
    vector<int> infectionDay(N, -1);
    
    // Start infection
    q.push(source);
    visited[source] = true;
    infectionDay[source] = 0;
    graph.setNodeStatus(source, "Infected");
    result.totalInfected++;
    result.timeComplexityNodesVisited++;

    uniform_real_distribution<> dis(0.0, 1.0);
    unordered_map<int, int> newlyInfectedPerDay;
    newlyInfectedPerDay[0] = 1;
    int maxQueueSize = 1;

    while (!q.empty()) {
        maxQueueSize = max(maxQueueSize, (int)q.size());
        int u = q.front();
        q.pop();

        int currentDay = infectionDay[u];

        for (int neighbor : graph.getNeighbors(u)) {
            result.timeComplexityEdgesExplored++;
            if (!visited[neighbor]) {
                if (dis(rng) <= beta) { // Infection succeeds
                    visited[neighbor] = true;
                    infectionDay[neighbor] = currentDay + 1;
                    graph.setNodeStatus(neighbor, "Infected");
                    q.push(neighbor);
                    
                    result.totalInfected++;
                    result.timeComplexityNodesVisited++;
                    newlyInfectedPerDay[currentDay + 1]++;
                }
            }
        }
    }

    auto end_time = high_resolution_clock::now();
    result.clockTimeMs = duration<double, std::milli>(end_time - start_time).count();
    result.maxSpaceUsed = maxQueueSize;

    // Output wave table
    cout << "\n--- BFS Infection Wave Table ---\n";
    cout << left << setw(10) << "Day" << setw(20) << "Newly Infected" << setw(20) << "Total Infected" << setw(15) << "% Population\n";
    cout << string(65, '-') << "\n";
    
    int runningTotal = 0;
    for (int day = 0; day < N; ++day) {
        if (newlyInfectedPerDay.find(day) == newlyInfectedPerDay.end() && runningTotal == result.totalInfected) break; 
        
        int newly = newlyInfectedPerDay[day];
        runningTotal += newly;

        if (newly > result.maxSingleDaySpread) {
            result.maxSingleDaySpread = newly;
            result.daysToPeak = day;
        }

        double percent = (double)runningTotal / N * 100.0;
        cout << left << setw(10) << day << setw(20) << newly << setw(20) << runningTotal << fixed << setprecision(2) << percent << "%\n";
    }

    cout << "\nMetrics:\n";
    cout << "Nodes Visited: " << result.timeComplexityNodesVisited << "\n";
    cout << "Edges Explored: " << result.timeComplexityEdgesExplored << "\n";
    cout << "Clock Time: " << result.clockTimeMs << " ms\n";

    return result;
}

// Simulate DFS Epidemic Spread using stack
// Time Complexity: O(V + E) worst case
// Space Complexity: O(V) for stack, visited array, and infection days
SimulationResult simulateDFS(Graph& graph, int source, double beta) {
    SimulationResult result = {0, 0, 0, 0, 0, 0, 0.0};
    int N = graph.getNumNodes();
    
    if (source < 0 || source >= N) {
        cerr << "Invalid source node.\n";
        return result;
    }

    graph.resetNodes();
    auto start_time = high_resolution_clock::now();

    stack<int> s;
    vector<bool> in_stack_or_visited(N, false);
    vector<int> infectionDay(N, -1);
    
    s.push(source);
    in_stack_or_visited[source] = true;
    infectionDay[source] = 0;
    
    uniform_real_distribution<> dis(0.0, 1.0);
    unordered_map<int, int> newlyInfectedPerDay;
    int maxStackSize = 1;

    while (!s.empty()) {
        maxStackSize = max(maxStackSize, (int)s.size());
        int u = s.top();
        s.pop();

        graph.setNodeStatus(u, "Infected");
        result.totalInfected++;
        result.timeComplexityNodesVisited++;
        int currentDay = infectionDay[u];
        newlyInfectedPerDay[currentDay]++;

        for (int neighbor : graph.getNeighbors(u)) {
            result.timeComplexityEdgesExplored++;
            if (!in_stack_or_visited[neighbor]) {
                if (dis(rng) <= beta) {
                    in_stack_or_visited[neighbor] = true;
                    infectionDay[neighbor] = currentDay + 1; 
                    s.push(neighbor);
                }
            }
        }
    }

    auto end_time = high_resolution_clock::now();
    result.clockTimeMs = duration<double, std::milli>(end_time - start_time).count();
    result.maxSpaceUsed = maxStackSize;

    // Output wave table
    cout << "\n--- DFS Infection Wave Table ---\n";
    cout << left << setw(10) << "Day" << setw(20) << "Newly Infected" << setw(20) << "Total Infected" << setw(15) << "% Population\n";
    cout << string(65, '-') << "\n";
    
    int runningTotal = 0;
    vector<int> days;
    for (auto const& pair : newlyInfectedPerDay) {
        days.push_back(pair.first);
    }
    sort(days.begin(), days.end());

    for (int day : days) {
        int newly = newlyInfectedPerDay[day];
        runningTotal += newly;
        
        if (newly > result.maxSingleDaySpread) {
            result.maxSingleDaySpread = newly;
            result.daysToPeak = day;
        }

        double percent = (double)runningTotal / N * 100.0;
        cout << left << setw(10) << day << setw(20) << newly << setw(20) << runningTotal << fixed << setprecision(2) << percent << "%\n";
    }

    cout << "\nMetrics:\n";
    cout << "Nodes Visited: " << result.timeComplexityNodesVisited << "\n";
    cout << "Edges Explored: " << result.timeComplexityEdgesExplored << "\n";
    cout << "Clock Time: " << result.clockTimeMs << " ms\n";

    return result;
}

int main() {
    int choice;
    Graph* currentGraph = nullptr;

    while (true) {
        cout << "\n============================================\n";
        cout << " EPIDEMIC SPREAD SIMULATOR (PART 1) \n";
        cout << "============================================\n";
        cout << "1. Generate random graph (Erdos-Renyi)\n";
        cout << "2. Input graph manually\n";
        cout << "3. Run BFS spread simulation\n";
        cout << "4. Run DFS spread simulation\n";
        cout << "5. Run BFS vs DFS comparison\n";
        cout << "6. Print current graph info\n";
        cout << "7. Reset simulation (clear infections)\n";
        cout << "0. Exit and save graph to file\n";
        cout << "Enter choice: ";
        
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) {
            if (currentGraph) {
                currentGraph->saveToFile("graph_state.txt");
                delete currentGraph;
            }
            cout << "Exiting to Part 2...\n";
            break;
        }

        if (choice == 1) {
            int N;
            double p;
            unsigned int seed;
            cout << "Enter Number of Nodes (N): ";
            cin >> N;
            cout << "Enter Edge Probability (0.0 to 1.0): ";
            cin >> p;
            cout << "Enter Random Seed: ";
            cin >> seed;
            
            if (currentGraph) delete currentGraph;
            currentGraph = new Graph(Graph::generateRandomGraph(N, p, seed));
            cout << "Random graph generated.\n";
            currentGraph->printGraph();
            
            int totalDegrees = 0;
            for(int i = 0; i < N; i++) totalDegrees += currentGraph->getDegree(i);
            cout << "Average Degree: " << (double)totalDegrees / N << "\n";

        } else if (choice == 2) {
            int N, E;
            cout << "Enter Number of Nodes (N): ";
            cin >> N;
            if (currentGraph) delete currentGraph;
            currentGraph = new Graph(N);
            
            cout << "Enter Number of Edges (E): ";
            cin >> E;
            cout << "Enter edges (u v) one per line:\n";
            for (int i = 0; i < E; ++i) {
                int u, v;
                cin >> u >> v;
                currentGraph->addEdge(u, v);
            }
            cout << "Manual graph created.\n";
            currentGraph->printGraph();

        } else if (choice == 3) {
            if (!currentGraph) { cout << "Generate a graph first.\n"; continue; }
            int source;
            double beta;
            cout << "Enter source node ID (0 to " << currentGraph->getNumNodes() - 1 << "): ";
            cin >> source;
            cout << "Enter infection probability beta (0.0 to 1.0): ";
            cin >> beta;
            simulateBFS(*currentGraph, source, beta);
            
        } else if (choice == 4) {
            if (!currentGraph) { cout << "Generate a graph first.\n"; continue; }
            int source;
            double beta;
            cout << "Enter source node ID (0 to " << currentGraph->getNumNodes() - 1 << "): ";
            cin >> source;
            cout << "Enter infection probability beta (0.0 to 1.0): ";
            cin >> beta;
            simulateDFS(*currentGraph, source, beta);
            
        } else if (choice == 5) {
            if (!currentGraph) { cout << "Generate a graph first.\n"; continue; }
            int source;
            double beta;
            cout << "Enter source node ID (0 to " << currentGraph->getNumNodes() - 1 << "): ";
            cin >> source;
            cout << "Enter infection probability beta (0.0 to 1.0): ";
            cin >> beta;

            cout << "\n[Running BFS...]\n";
            SimulationResult bfsRes = simulateBFS(*currentGraph, source, beta);
            
            cout << "\n[Running DFS...]\n";
            SimulationResult dfsRes = simulateDFS(*currentGraph, source, beta);

            cout << "\n=== ALGORITHM COMPARISON ===\n";
            cout << left << setw(25) << "Metric" << setw(20) << "BFS Result" << setw(20) << "DFS Result\n";
            cout << string(65, '-') << "\n";
            cout << left << setw(25) << "Total Infected" << setw(20) << bfsRes.totalInfected << setw(20) << dfsRes.totalInfected << "\n";
            cout << left << setw(25) << "Days to Peak" << setw(20) << bfsRes.daysToPeak << setw(20) << dfsRes.daysToPeak << "\n";
            cout << left << setw(25) << "Max Single-Day Spread" << setw(20) << bfsRes.maxSingleDaySpread << setw(20) << dfsRes.maxSingleDaySpread << "\n";
            cout << left << setw(25) << "Time Complexity" << setw(20) << "O(V+E)" << setw(20) << "O(V+E)\n";
            cout << left << setw(25) << "Space Used (max nodes)" << setw(20) << bfsRes.maxSpaceUsed << setw(20) << dfsRes.maxSpaceUsed << "\n";
            cout << left << setw(25) << "Clock Time (ms)" << setw(20) << bfsRes.clockTimeMs << setw(20) << dfsRes.clockTimeMs << "\n";

            cout << "\n--- Why BFS is Better for Epidemic Spread Modeling ---\n";
            cout << "BFS processes the graph level-by-level, effectively simulating 'days' in a real-world epidemic.\n";
            cout << "In real life, a person infects all their contacts simultaneously (or within a short timeframe),\n";
            cout << "and then those contacts go on to infect others on the next day (level). This radial expansion\n";
            cout << "perfectly matches a Queue's FIFO behavior.\n\n";
            cout << "DFS, on the other hand, follows a single chain of transmission deeply until it dead-ends.\n";
            cout << "This means DFS implies a sequential spread (Person A infects B, B infects C, C infects D...)\n";
            cout << "before returning to infect A's other neighbors. In reality, diseases spread concurrently,\n";
            cout << "making DFS completely unrealistic for temporal modeling of outbreaks.\n";

        } else if (choice == 6) {
            if (currentGraph) currentGraph->printGraph();
            else cout << "Graph is empty.\n";
        } else if (choice == 7) {
            if (currentGraph) {
                currentGraph->resetNodes();
                cout << "Simulation reset. All nodes healthy.\n";
            }
        } else {
            cout << "Invalid choice.\n";
        }
    }

    return 0;
}
