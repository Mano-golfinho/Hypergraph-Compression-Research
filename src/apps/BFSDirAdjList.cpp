#include <iostream>
#include <string>
#include <vector>
#include <queue>
#include <unordered_map>
#include <random>
#include <ctime>
#include "../../include/adjListDirTest.h"

using namespace std;

const int N = 10;

// BFS on directed hypergraph (AdjList representation)
void computeDir(vector<vector<int>> &hyperEdgeTail,
                vector<vector<int>> &hyperEdgeHead,
                vector<vector<int>> &vertexOut,
                vector<vector<int>> &vertexIn)
{
    if (vertexOut.empty()) return;
    
    default_random_engine seed(time(NULL));
    mt19937_64 gen(seed());
    int maxV = int(vertexOut.size()) - 1;
    uniform_int_distribution<int> dist(0, maxV);
    
    for (int k = 0; k < N; k++)
    {
        int startV = dist(gen);
        queue<int> q;
        q.push(startV);
        vector<bool> visitVertex(vertexOut.size(), false);
        vector<bool> visitEdge(hyperEdgeHead.size(), false);
        visitVertex[startV] = true;
        
        while (!q.empty())
        {
            int u = q.front();
            q.pop();
            
            // Traverse outgoing hyperedges (u is in tail)
            for (int e : vertexOut[u])
            {
                if (!visitEdge[e])
                {
                    visitEdge[e] = true;
                    
                    // Visit all head vertices of this hyperedge
                    for (int v : hyperEdgeHead[e])
                    {
                        if (!visitVertex[v])
                        {
                            visitVertex[v] = true;
                            q.push(v);
                        }
                    }
                }
            }
        }
    }
}


int main(int argc, char* argv[]) {
    return runAdjListBenchmark(argc, argv);
}

