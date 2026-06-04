#include <iostream>
#include <string>
#include <vector>
#include <queue>
#include <unordered_map>
#include <random>
#include <ctime>
#include "../../include/oneDimArrayDirTest.h"

using namespace std;

const int N = 10;

// BFS on directed hypergraph
// Traversal follows directed edges: from tail vertices through hyperedge to head vertices
void computeDir(vector<DirVertex> &vertexSet, vector<int> &vOutSet, vector<int> &vInSet,
                vector<DirHyperedge> &hyperedgeSet, vector<int> &tailSet, vector<int> &headSet)
{
    if (vertexSet.empty()) return;

    default_random_engine seed(time(NULL));
    mt19937_64 gen(seed());
    int maxV = int(vertexSet.size()) - 1;
    uniform_int_distribution<int> dist(0, maxV);
    
    for (int k = 0; k < N; k++)
    {
        int startV = dist(gen);
        queue<int> q;
        q.push(startV);
        vector<bool> visitVertex(vertexSet.size(), false);
        vector<bool> visitEdge(hyperedgeSet.size(), false);
        visitVertex[startV] = true;
        
        while (!q.empty())
        {
            int u = q.front();
            q.pop();
            
            // Traverse outgoing hyperedges (u is in tail)
            for (int i = vertexSet[u].outPosStart; i < vertexSet[u].outPosEnd; i++)
            {
                int e = vOutSet[i];
                if (!visitEdge[e])
                {
                    visitEdge[e] = true;
                    
                    // Visit all head vertices of this hyperedge
                    int headStart = hyperedgeSet[e].headPosStart;
                    int headEnd = hyperedgeSet[e].headPosEnd;
                    for (int j = headStart; j < headEnd; j++)
                    {
                        int v = headSet[j];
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
    return runOneDimArrayBenchmark(argc, argv);
}

