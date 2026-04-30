#include <iostream>
#include <vector>
#include <string>
#include <queue>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <random>
#include <chrono>
#include <iomanip>
#include <set>

using namespace std;
using namespace std::chrono;

// Student Names: Alex, Ankush
// Roll Numbers: 101, 102

struct Node {
    int id;
    string status; // "Healthy", "Infected", "Immune"
    int degree;
};

class Graph {
private:
    int N;
    vector<Node> nodes;
    vector<vector<int>> adjList;
    int E;

public:
    Graph(int n = 0) : N(n), E(0) {
        nodes.resize(N);
        adjList.resize(N);
        for (int i = 0; i < N; ++i) {
            nodes[i] = {i, "Healthy", 0};
        }
    }

    void addEdge(int u, int v) {
        if (u < 0 || u >= N || v < 0 || v >= N || u == v) return;
        adjList[u].push_back(v);
        adjList[v].push_back(u);
        nodes[u].degree++;
        nodes[v].degree++;
        E++;
    }

    int getNumNodes() const { return N; }
    int getNumEdges() const { return E / 2; }
    const vector<int>& getNeighbors(int u) const { return adjList[u]; }
    int getDegree(int u) const { return nodes[u].degree; }
    string getStatus(int u) const { return nodes[u].status; }
    
    void setNodeStatus(int u, const string& status) {
        if (u >= 0 && u < N) nodes[u].status = status;
    }

    void resetNodes() {
        for (int i = 0; i < N; ++i) {
            if (nodes[i].status != "Immune") {
                nodes[i].status = "Healthy";
            }
        }
    }

    void loadFromFile(const string& filename) {
        ifstream inFile(filename);
        if (!inFile.is_open()) {
            cerr << "Failed to open " << filename << "\n";
            return;
        }

        string line, label;
        while (getline(inFile, line)) {
            if (line.rfind("NODES:", 0) == 0) {
                stringstream ss(line);
                ss >> label >> N;
                nodes.assign(N, {0, "Healthy", 0});
                for (int i = 0; i < N; ++i) nodes[i].id = i;
                adjList.assign(N, vector<int>());
                E = 0;
            } else if (line.rfind("ADJ:", 0) == 0) {
                for (int i = 0; i < N; ++i) {
                    getline(inFile, line);
                    stringstream ss(line);
                    int u, v;
                    ss >> u;
                    while (ss >> v) {
                        adjList[u].push_back(v);
                        nodes[u].degree++;
                        E++;
                    }
                }
            } else if (line.rfind("STATUS:", 0) == 0) {
                for (int i = 0; i < N; ++i) {
                    getline(inFile, line);
                    stringstream ss(line);
                    int u;
                    string status;
                    ss >> u >> status;
                    nodes[u].status = status;
                }
            }
        }
        inFile.close();
    }
};

// BFS Epidemic Spread function specific for Part 2 fitness eval
// Time Complexity: O(V + E)
// Space Complexity: O(V)
int simulateBFSForEvaluation(Graph& graph, double beta, mt19937& rng) {
    int N = graph.getNumNodes();
    graph.resetNodes();

    int source = -1;
    for (int i = 0; i < N; ++i) {
        if (graph.getStatus(i) == "Healthy") {
            source = i;
            break;
        }
    }
    if (source == -1) return 0; // No one to infect

    queue<int> q;
    vector<bool> visited(N, false);
    
    q.push(source);
    visited[source] = true;
    int totalInfected = 1;
    
    uniform_real_distribution<> dis(0.0, 1.0);

    while (!q.empty()) {
        int u = q.front();
        q.pop();

        for (int neighbor : graph.getNeighbors(u)) {
            if (!visited[neighbor] && graph.getStatus(neighbor) != "Immune") {
                if (dis(rng) <= beta) {
                    visited[neighbor] = true;
                    q.push(neighbor);
                    totalInfected++;
                }
            }
        }
    }
    return totalInfected;
}

// Strategy 1: Random
// Time Complexity: O(N) to find healthy + O(K) to select
// Space Complexity: O(N) for indices
void strategyRandom(Graph graph, int K, unsigned int seed, int& infectedResult, vector<int>& vaccinatedNodes) {
    auto start_time = high_resolution_clock::now();
    int N = graph.getNumNodes();
    vector<int> healthyNodes;
    for (int i = 0; i < N; ++i) {
        if (graph.getStatus(i) == "Healthy") healthyNodes.push_back(i);
    }

    mt19937 rng(seed);
    shuffle(healthyNodes.begin(), healthyNodes.end(), rng);
    
    vaccinatedNodes.clear();
    int limit = min(K, (int)healthyNodes.size());
    for (int i = 0; i < limit; ++i) {
        vaccinatedNodes.push_back(healthyNodes[i]);
        graph.setNodeStatus(healthyNodes[i], "Immune");
    }

    auto end_time = high_resolution_clock::now();
    double time_ms = duration<double, milli>(end_time - start_time).count();

    infectedResult = simulateBFSForEvaluation(graph, 0.6, rng);
    double pct = (double)infectedResult / N * 100;
    
    cout << "\n[Strategy 1 — Random]\n";
    cout << "Vaccinated Nodes: ";
    for (int v : vaccinatedNodes) cout << v << " ";
    cout << "\nTotal Infected: " << infectedResult << " (" << fixed << setprecision(2) << pct << "%)\n";
    cout << "Selection Time: " << time_ms << " ms\n";
}

// Strategy 2: Greedy
// Time Complexity: O(N log N) for priority queue
// Space Complexity: O(N)
void strategyGreedy(Graph graph, int K, unsigned int seed, int& infectedResult, vector<int>& vaccinatedNodes) {
    auto start_time = high_resolution_clock::now();
    int N = graph.getNumNodes();
    
    priority_queue<pair<int, int>> pq;
    for (int i = 0; i < N; ++i) {
        if (graph.getStatus(i) == "Healthy") pq.push({graph.getDegree(i), i});
    }

    vaccinatedNodes.clear();
    int limit = min(K, (int)pq.size());
    cout << "\n[Strategy 2 — Greedy]\n";
    cout << "Targets network hubs — fragmenting transmission pathways\n";
    cout << "Vaccinated Nodes (Degree): ";
    for (int i = 0; i < limit; ++i) {
        int u = pq.top().second;
        int d = pq.top().first;
        pq.pop();
        vaccinatedNodes.push_back(u);
        graph.setNodeStatus(u, "Immune");
        cout << u << "(" << d << ") ";
    }
    cout << "\n";

    auto end_time = high_resolution_clock::now();
    double time_ms = duration<double, milli>(end_time - start_time).count();

    mt19937 rng(seed);
    infectedResult = simulateBFSForEvaluation(graph, 0.6, rng);
    double pct = (double)infectedResult / N * 100;
    
    cout << "Total Infected: " << infectedResult << " (" << fixed << setprecision(2) << pct << "%)\n";
    cout << "Selection Time: " << time_ms << " ms\n";
}

// Strategy 3: Dynamic Programming (0/1 Knapsack)
// Time Complexity: O(N * K)
// Space Complexity: O(N * K) or O(K) depending on threshold
void strategyDP(Graph graph, int K, unsigned int seed, int& infectedResult, vector<int>& vaccinatedNodes) {
    auto start_time = high_resolution_clock::now();
    int N = graph.getNumNodes();
    
    vector<int> healthyNodes;
    vector<int> degrees;
    for (int i = 0; i < N; ++i) {
        if (graph.getStatus(i) == "Healthy") {
            healthyNodes.push_back(i);
            degrees.push_back(graph.getDegree(i));
        }
    }

    int M = healthyNodes.size();
    K = min(K, M);
    vaccinatedNodes.clear();
    int maxCoverage = 0;

    cout << "\n[Strategy 3 — Dynamic Programming (0/1 Knapsack)]\n";

    if ((long long)M * K > 500000) {
        cout << "WARNING: N*K > 500000. Using rolling array O(K) space. Backtracking unavailable.\n";
        vector<int> dp(K + 1, 0);
        for (int i = 0; i < M; ++i) {
            for (int w = K; w >= 1; --w) dp[w] = max(dp[w], dp[w - 1] + degrees[i]);
        }
        maxCoverage = dp[K];
        priority_queue<pair<int, int>> pq;
        for (int i = 0; i < M; ++i) pq.push({degrees[i], healthyNodes[i]});
        for (int i = 0; i < K; ++i) {
            vaccinatedNodes.push_back(pq.top().second);
            graph.setNodeStatus(pq.top().second, "Immune");
            pq.pop();
        }
    } else {
        vector<vector<int>> dp(M + 1, vector<int>(K + 1, 0));
        for (int i = 1; i <= M; ++i) {
            for (int w = 1; w <= K; ++w) {
                if (1 <= w) dp[i][w] = max(dp[i - 1][w], dp[i - 1][w - 1] + degrees[i - 1]);
                else dp[i][w] = dp[i - 1][w];
            }
        }
        
        cout << "DP Table (First 8x8):\n";
        for (int i = 0; i <= min(M, 8); ++i) {
            for (int w = 0; w <= min(K, 8); ++w) cout << setw(4) << dp[i][w] << " ";
            cout << "\n";
        }

        maxCoverage = dp[M][K];
        int w = K;
        for (int i = M; i > 0 && w > 0; --i) {
            if (dp[i][w] != dp[i - 1][w]) {
                vaccinatedNodes.push_back(healthyNodes[i - 1]);
                graph.setNodeStatus(healthyNodes[i - 1], "Immune");
                w--;
            }
        }
    }

    auto end_time = high_resolution_clock::now();
    double time_ms = duration<double, milli>(end_time - start_time).count();

    mt19937 rng(seed);
    infectedResult = simulateBFSForEvaluation(graph, 0.6, rng);
    double pct = (double)infectedResult / N * 100;
    
    cout << "Vaccinated Nodes: ";
    for (int v : vaccinatedNodes) cout << v << " ";
    cout << "\nTotal Coverage Value: " << maxCoverage << "\n";
    cout << "Total Infected: " << infectedResult << " (" << fixed << setprecision(2) << pct << "%)\n";
    cout << "Selection Time: " << time_ms << " ms\n";
}

// Strategy 4: Genetic Algorithm
// Time Complexity: O(generations * pop_size * (V+E))
// Space Complexity: O(pop_size * N)
void fixChromosome(vector<int>& chromo, int K, mt19937& rng) {
    int ones = 0;
    for (int bit : chromo) if (bit) ones++;
    
    while (ones > K) {
        int idx = uniform_int_distribution<>(0, chromo.size() - 1)(rng);
        if (chromo[idx] == 1) { chromo[idx] = 0; ones--; }
    }
    while (ones < K) {
        int idx = uniform_int_distribution<>(0, chromo.size() - 1)(rng);
        if (chromo[idx] == 0) { chromo[idx] = 1; ones++; }
    }
}

int evaluateFitness(const vector<int>& chromo, Graph graph, double beta, mt19937& rng, int baseInfected) {
    for (int i = 0; i < chromo.size(); ++i) {
        if (chromo[i]) graph.setNodeStatus(i, "Immune");
    }
    int infected = simulateBFSForEvaluation(graph, beta, rng);
    return baseInfected - infected; // Lives saved
}

void strategyGA(Graph graph, int K, unsigned int seed, int& infectedResult, vector<int>& vaccinatedNodes) {
    auto start_time = high_resolution_clock::now();
    int N = graph.getNumNodes();
    cout << "\n[Strategy 4 — Genetic Algorithm]\n";
    
    mt19937 rng(seed);
    int baseInfected = simulateBFSForEvaluation(graph, 0.6, rng); // without vaccination

    int popSize = 50, generations = 100, tournamentSize = 5;
    double crossoverRate = 0.8, mutationRate = 0.02;

    vector<vector<int>> population(popSize, vector<int>(N, 0));
    vector<int> fitness(popSize, 0);

    for (int i = 0; i < popSize; ++i) {
        for (int j = 0; j < K; ++j) population[i][j] = 1;
        shuffle(population[i].begin(), population[i].end(), rng);
        fitness[i] = evaluateFitness(population[i], graph, 0.6, rng, baseInfected);
    }

    int bestGlobalFitness = -1, prevBest = -1, plateauGen = -1;
    vector<int> bestGlobalChromo;

    for (int gen = 1; gen <= generations; ++gen) {
        vector<pair<int, int>> sortedPop;
        int sumFit = 0;
        for (int i = 0; i < popSize; ++i) {
            sortedPop.push_back({fitness[i], i});
            sumFit += fitness[i];
        }
        sort(sortedPop.rbegin(), sortedPop.rend()); // desc

        int currentBest = sortedPop[0].first;
        if (currentBest > bestGlobalFitness) {
            bestGlobalFitness = currentBest;
            bestGlobalChromo = population[sortedPop[0].second];
        } else if (plateauGen == -1 && currentBest == prevBest && gen > 20) {
            plateauGen = gen; 
        }
        prevBest = currentBest;

        if (gen % 10 == 0) {
            double avgFit = (double)sumFit / popSize;
            cout << "Gen " << setw(3) << gen << " | Best Fitness: " << setw(4) << currentBest 
                 << " | Avg Fitness: " << fixed << setprecision(2) << avgFit << "\n";
        }

        vector<vector<int>> nextPop;
        nextPop.push_back(population[sortedPop[0].second]); // Elitism
        nextPop.push_back(population[sortedPop[1].second]);

        uniform_real_distribution<> probDis(0.0, 1.0);
        uniform_int_distribution<> tourDis(0, popSize - 1);

        while (nextPop.size() < popSize) {
            int p1 = tourDis(rng), p2 = tourDis(rng);
            for(int t=0; t<tournamentSize-1; ++t) {
                int c = tourDis(rng);
                if(fitness[c] > fitness[p1]) p1 = c;
                c = tourDis(rng);
                if(fitness[c] > fitness[p2]) p2 = c;
            }

            vector<int> c1 = population[p1], c2 = population[p2];

            if (probDis(rng) < crossoverRate) {
                int point = uniform_int_distribution<>(1, N - 2)(rng);
                for (int i = point; i < N; ++i) swap(c1[i], c2[i]);
                fixChromosome(c1, K, rng); fixChromosome(c2, K, rng);
            }

            for (int i = 0; i < N; ++i) {
                if (probDis(rng) < mutationRate) c1[i] = 1 - c1[i];
                if (probDis(rng) < mutationRate) c2[i] = 1 - c2[i];
            }
            fixChromosome(c1, K, rng); fixChromosome(c2, K, rng);

            nextPop.push_back(c1);
            if (nextPop.size() < popSize) nextPop.push_back(c2);
        }

        population = nextPop;
        for (int i = 0; i < popSize; ++i) {
            fitness[i] = evaluateFitness(population[i], graph, 0.6, rng, baseInfected);
        }
    }

    vaccinatedNodes.clear();
    for (int i = 0; i < N; ++i) {
        if (bestGlobalChromo[i]) { vaccinatedNodes.push_back(i); graph.setNodeStatus(i, "Immune"); }
    }

    auto end_time = high_resolution_clock::now();
    double time_ms = duration<double, milli>(end_time - start_time).count();

    infectedResult = simulateBFSForEvaluation(graph, 0.6, rng);
    double pct = (double)infectedResult / N * 100;
    
    cout << "Vaccinated Nodes: ";
    for (int v : vaccinatedNodes) cout << v << " ";
    cout << "\nFinal Fitness Score (Lives Saved): " << bestGlobalFitness << "\n";
    if(plateauGen != -1) cout << "Convergence: Fitness plateaued around generation " << plateauGen << "\n";
    cout << "Total Infected: " << infectedResult << " (" << fixed << setprecision(2) << pct << "%)\n";
    cout << "Selection Time: " << time_ms << " ms\n";
}

int main() {
    Graph graph;
    int budgetK = 0;
    unsigned int seed = 42;
    int randInf = -1, greedyInf = -1, dpInf = -1, gaInf = -1;
    vector<int> randNodes, greedyNodes, dpNodes, gaNodes, bestNodes;
    string bestName = "None";

    while (true) {
        cout << "\n============================================\n";
        cout << " EPIDEMIC VACCINATION SIMULATOR (PART 2) \n";
        cout << "============================================\n";
        cout << "1. Load graph from file\n";
        cout << "2. Set vaccine budget K & seed\n";
        cout << "3. Run Random vaccination\n";
        cout << "4. Run Greedy vaccination\n";
        cout << "5. Run DP vaccination\n";
        cout << "6. Run Genetic Algorithm vaccination\n";
        cout << "7. Run ALL four strategies\n";
        cout << "0. Save results and exit\n";
        cout << "Enter choice: ";
        
        int choice;
        if (!(cin >> choice)) { cin.clear(); cin.ignore(10000, '\n'); continue; }

        if (choice == 0) {
            ofstream out("vaccination_result.txt");
            out << "BUDGET: " << budgetK << "\n";
            out << "STRATEGY_RANDOM_INFECTED: " << randInf << "\n";
            out << "STRATEGY_RANDOM_NODES: "; for (int v : randNodes) out << v << " "; out << "\n";
            out << "STRATEGY_GREEDY_INFECTED: " << greedyInf << "\n";
            out << "STRATEGY_GREEDY_NODES: "; for (int v : greedyNodes) out << v << " "; out << "\n";
            out << "STRATEGY_DP_INFECTED: " << dpInf << "\n";
            out << "STRATEGY_DP_NODES: "; for (int v : dpNodes) out << v << " "; out << "\n";
            out << "STRATEGY_GA_INFECTED: " << gaInf << "\n";
            out << "STRATEGY_GA_NODES: "; for (int v : gaNodes) out << v << " "; out << "\n";
            out << "BEST_STRATEGY: " << bestName << "\n";
            out << "BEST_VACCINATED_NODES: ";
            for (int v : bestNodes) out << v << " ";
            out << "\n";
            out.close();
            cout << "Saved to vaccination_result.txt. Exiting to Part 3...\n";
            break;
        }

        if (choice == 1) {
            graph.loadFromFile("graph_state.txt");
            int infCount = 0;
            for(int i=0; i<graph.getNumNodes(); ++i) if(graph.getStatus(i) == "Infected") infCount++;
            cout << "Graph loaded: " << graph.getNumNodes() << " nodes, " << graph.getNumEdges() << " edges.\n";
            cout << "Currently infected: " << infCount << " nodes.\n";
        } else if (choice == 2) {
            cout << "Enter vaccine budget K: "; cin >> budgetK;
            cout << "Enter random seed: "; cin >> seed;
            cout << "Budget set to " << budgetK << ", Seed to " << seed << "\n";
        } else if (choice >= 3 && choice <= 7) {
            if (graph.getNumNodes() == 0) { cout << "Load graph first!\n"; continue; }
            if (budgetK == 0) { cout << "Set budget > 0 first!\n"; continue; }
            
            vector<int> vNodes;
            int infRes;
            
            if (choice == 3 || choice == 7) {
                strategyRandom(graph, budgetK, seed, infRes, vNodes);
                randInf = infRes; randNodes = vNodes;
                if (bestName == "None" || infRes < greedyInf) { bestNodes = vNodes; bestName = "Random"; }
            }
            if (choice == 4 || choice == 7) {
                strategyGreedy(graph, budgetK, seed, infRes, vNodes);
                greedyInf = infRes; greedyNodes = vNodes;
                if (bestName == "None" || infRes < randInf) { bestNodes = vNodes; bestName = "Greedy"; }
            }
            if (choice == 5 || choice == 7) {
                strategyDP(graph, budgetK, seed, infRes, vNodes);
                dpInf = infRes; dpNodes = vNodes;
                int currentBestInf = (bestName=="Greedy") ? greedyInf : randInf;
                if (infRes < currentBestInf || bestName == "None") { bestNodes = vNodes; bestName = "DP"; }
            }
            if (choice == 6 || choice == 7) {
                strategyGA(graph, budgetK, seed, infRes, vNodes);
                gaInf = infRes; gaNodes = vNodes;
                int currentBestInf = dpInf != -1 ? dpInf : (greedyInf != -1 ? greedyInf : randInf);
                if (infRes < currentBestInf || bestName == "None") { bestNodes = vNodes; bestName = "Genetic Algorithm"; }
            }
        }
    }
    return 0;
}
