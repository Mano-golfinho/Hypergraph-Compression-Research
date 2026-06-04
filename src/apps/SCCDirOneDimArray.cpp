#include <iostream>
#include <string>
#include <vector>
#include <stack>
#include <unordered_map>
#include <functional>
#include <algorithm>
#include "../../include/oneDimArrayDirTest.h"

using namespace std;

const int N = 10;

// Strongly Connected Components on directed hypergraph using Tarjan's algorithm
void computeDir(vector<DirVertex> &vertexSet, vector<int> &vOutSet, vector<int> &vInSet,
                vector<DirHyperedge> &hyperedgeSet, vector<int> &tailSet, vector<int> &headSet)
{
    for (int run = 0; run < N; run++)
    {
        int numVertices = vertexSet.size();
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
            
            // Visit successors via outgoing hyperedges
            for (int i = vertexSet[v].outPosStart; i < vertexSet[v].outPosEnd; i++)
            {
                int e = vOutSet[i];
                int headStart = hyperedgeSet[e].headPosStart;
                int headEnd = hyperedgeSet[e].headPosEnd;
                
                for (int j = headStart; j < headEnd; j++)
                {
                    int w = headSet[j];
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
                do {
                    w = S.top();
                    S.pop();
                    onStack[w] = false;
                    scc.push_back(w);
                } while (w != v);
                sccs.push_back(scc);
            }
        };
        
        for (int v = 0; v < numVertices; v++)
        {
            if (index[v] == -1)
                strongConnect(v);
        }
    }
}


int main(int argc, char* argv[]) {
    return runOneDimArrayBenchmark(argc, argv);
}

