#include <iostream>
#include <string>
#include <vector>
#include <stack>
#include <unordered_map>
#include <functional>
#include <algorithm>
#include "../../include/adjListDirTest.h"

using namespace std;

const int N = 10;

// Strongly Connected Components on directed hypergraph (AdjList representation)
void computeDir(vector<vector<int>> &hyperEdgeTail,
                vector<vector<int>> &hyperEdgeHead,
                vector<vector<int>> &vertexOut,
                vector<vector<int>> &vertexIn)
{
    for (int run = 0; run < N; run++)
    {
        int numVertices = vertexOut.size();
        vector<int> index(numVertices, -1);
        vector<int> lowlink(numVertices, -1);
        vector<bool> onStack(numVertices, false);
        stack<int> S;
        int currentIndex = 0;
        vector<vector<int>> sccs;
        
        // Tarjan's DFS
        function<void(int)> strongConnect = [&](int v) {
            index[v] = currentIndex;
            lowlink[v] = currentIndex;
            currentIndex++;
            S.push(v);
            onStack[v] = true;
            
            // Traverse outgoing hyperedges
            for (int e : vertexOut[v])
            {
                // Visit all head vertices
                for (int w : hyperEdgeHead[e])
                {
                    if (index[w] == -1)
                    {
                        strongConnect(w);
                        lowlink[v] = min(lowlink[v], lowlink[w]);
                    }
                    else if (onStack[w])
                    {
                        lowlink[v] = min(lowlink[v], index[w]);
                    }
                }
            }
            
            // Root of SCC
            if (lowlink[v] == index[v])
            {
                vector<int> scc;
                int w;
                do
                {
                    w = S.top();
                    S.pop();
                    onStack[w] = false;
                    scc.push_back(w);
                } while (w != v);
                sccs.push_back(scc);
            }
        };
        
        // Run Tarjan's algorithm
        for (int v = 0; v < numVertices; v++)
        {
            if (index[v] == -1)
                strongConnect(v);
        }
    }
}


int main(int argc, char* argv[]) {
    return runAdjListBenchmark(argc, argv);
}

