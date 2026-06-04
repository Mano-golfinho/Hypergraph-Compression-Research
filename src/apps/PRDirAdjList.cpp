#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <cmath>
#include <algorithm>
#include "../../include/adjListDirTest.h"

using namespace std;

const int MAX_ITER = 10;
const double DAMPING = 0.85;
const double EPSILON = 1e-6;

// PageRank on directed hypergraph (AdjList representation)
void computeDir(vector<vector<int>> &hyperEdgeTail,
                vector<vector<int>> &hyperEdgeHead,
                vector<vector<int>> &vertexOut,
                vector<vector<int>> &vertexIn)
{
    if (vertexOut.empty()) return;
    int numVertices = vertexOut.size();
    vector<double> rank(numVertices, 1.0 / numVertices);
    vector<double> newRank(numVertices);
    
    for (int iter = 0; iter < MAX_ITER; iter++)
    {
        double danglingRank = 0.0;
        for (int v = 0; v < numVertices; v++)
        {
            if (vertexOut[v].empty())
                danglingRank += rank[v];
        }
        
        double baseRank = (1.0 - DAMPING) / numVertices + (DAMPING * danglingRank) / numVertices;
        fill(newRank.begin(), newRank.end(), baseRank);
        
        double leakedRank = 0.0;
        
        // For each hyperedge, distribute rank from tail to head
        for (size_t e = 0; e < hyperEdgeTail.size(); e++)
        {
            double tailRank = 0.0;
            for (int u : hyperEdgeTail[e])
            {
                int outDegree = vertexOut[u].size();
                if (outDegree > 0)
                    tailRank += rank[u] / outDegree;
            }
            
            const auto& headVerts = hyperEdgeHead[e];
            if (!headVerts.empty())
            {
                double contribution = DAMPING * tailRank / headVerts.size();
                for (int v : headVerts)
                {
                    newRank[v] += contribution;
                }
            }
            else
            {
                leakedRank += tailRank;
            }
        }
        
        if (leakedRank > 0.0)
        {
            double extra = (DAMPING * leakedRank) / numVertices;
            for (int v = 0; v < numVertices; v++)
            {
                newRank[v] += extra;
            }
        }
        
        // Check convergence
        double diff = 0.0;
        for (int v = 0; v < numVertices; v++)
        {
            diff += abs(newRank[v] - rank[v]);
        }
        
        rank = newRank;
        
        if (diff < EPSILON)
            break;
    }
}


int main(int argc, char* argv[]) {
    return runAdjListBenchmark(argc, argv);
}

