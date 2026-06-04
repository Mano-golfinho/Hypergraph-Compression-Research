#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <cmath>
#include <algorithm>
#include "../../include/oneDimArrayDirTest.h"

using namespace std;

const double DAMPING = 0.85;
const double EPSILON = 1e-6;
const int MAX_ITER = 10;  // 与AdjList版本一�?

// PageRank on directed hypergraph
// Forward propagation: from tail vertices to head vertices through hyperedges
void computeDir(vector<DirVertex> &vertexSet, vector<int> &vOutSet, vector<int> &vInSet,
                vector<DirHyperedge> &hyperedgeSet, vector<int> &tailSet, vector<int> &headSet)
{
    if (vertexSet.empty()) return;
    int numVertices = vertexSet.size();
    vector<double> rank(numVertices, 1.0 / numVertices);
    vector<double> newRank(numVertices);
    
    for (int iter = 0; iter < MAX_ITER; iter++)
    {
        double danglingRank = 0.0;
        for (int v = 0; v < numVertices; v++)
        {
            if (vertexSet[v].outPosEnd == vertexSet[v].outPosStart)
                danglingRank += rank[v];
        }
        
        double baseRank = (1.0 - DAMPING) / numVertices + (DAMPING * danglingRank) / numVertices;
        fill(newRank.begin(), newRank.end(), baseRank);
        
        double leakedRank = 0.0;
        
        // For each hyperedge, distribute rank from tail to head
        for (size_t e = 0; e < hyperedgeSet.size(); e++)
        {
            // Collect rank from tail vertices
            double tailRank = 0.0;
            int tailStart = hyperedgeSet[e].tailPosStart;
            int tailEnd = hyperedgeSet[e].tailPosEnd;
            int tailSize = tailEnd - tailStart;
            
            for (int i = tailStart; i < tailEnd; i++)
            {
                int v = tailSet[i];
                int outDegree = vertexSet[v].outPosEnd - vertexSet[v].outPosStart;
                if (outDegree > 0)
                    tailRank += rank[v] / outDegree;
            }
            
            // Distribute to head vertices
            int headStart = hyperedgeSet[e].headPosStart;
            int headEnd = hyperedgeSet[e].headPosEnd;
            int headSize = headEnd - headStart;
            
            if (headSize > 0)
            {
                double contribution = DAMPING * tailRank / headSize;
                for (int j = headStart; j < headEnd; j++)
                {
                    int u = headSet[j];
                    newRank[u] += contribution;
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
    return runOneDimArrayBenchmark(argc, argv);
}

