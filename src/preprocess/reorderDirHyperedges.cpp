#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <unordered_map>
#include <omp.h>
#include "../../include/dirHypergraphUtils.h"
#include "../../include/dirReordering.h"

using namespace std;

void reorderHyperedges(const string &datasetName,
                       const string &inputPath,
                       const string &outputPath,
                       const DirReorderConfig &config)
{
#pragma omp critical
    cout << "Processing " << datasetName << " (hyperedge reordering)..." << endl;
    
    // Load directed hypergraph
    vector<vector<int>> tails;
    vector<vector<int>> heads;
    unordered_map<int, vector<int>> vertexOut;
    unordered_map<int, vector<int>> vertexIn;
    
    string filename = inputPath + datasetName;
    loadDirHypergraph(filename, tails, heads, vertexOut, vertexIn);
    
#pragma omp critical
    cout << "  Loaded: " << tails.size() << " hyperedges, "
         << (vertexOut.size() + vertexIn.size()) << " vertices" << endl;
    
    // Reorder hyperedges using greedy windowed algorithm
#pragma omp critical
    cout << "  Reordering hyperedges (w=" << config.w << ")..." << endl;
    vector<int> edgeOrder = greedyHyperedgeReorder(tails, heads, config);
    
    // Determine natural vertex order (before modifying anything)
    vector<int> vertexOrder;
    set<int> allVertices;
    for (const auto &p : vertexOut) allVertices.insert(p.first);
    for (const auto &p : vertexIn) allVertices.insert(p.first);
    for (int v : allVertices) vertexOrder.push_back(v);
    
    // Remap vertex IDs to 0...V-1
    unordered_map<int, int> oldToNewV;
    for (size_t i = 0; i < vertexOrder.size(); i++)
        oldToNewV[vertexOrder[i]] = i;
        
    // Reorder the tail/head arrays according to edgeOrder and remap vertices
    vector<vector<int>> newTails(tails.size());
    vector<vector<int>> newHeads(heads.size());
    for (size_t i = 0; i < edgeOrder.size(); i++)
    {
        vector<int> curTail = tails[edgeOrder[i]];
        for (int &v : curTail)
        {
            if (oldToNewV.find(v) != oldToNewV.end())
                v = oldToNewV[v];
        }
        newTails[i] = curTail;
        
        vector<int> curHead = heads[edgeOrder[i]];
        for (int &v : curHead)
        {
            if (oldToNewV.find(v) != oldToNewV.end())
                v = oldToNewV[v];
        }
        newHeads[i] = curHead;
    }
    tails = newTails;
    heads = newHeads;
    
    // Rebuild vertex incident lists with new edge IDs
    unordered_map<int, vector<int>> newVertexOut;
    unordered_map<int, vector<int>> newVertexIn;
    for (size_t e = 0; e < tails.size(); e++)
    {
        for (int v : tails[e])
            newVertexOut[v].push_back(e);
        for (int v : heads[e])
            newVertexIn[v].push_back(e);
    }
    // Create sequential vertex order after remapping
    vector<int> finalVertexOrder;
    for (size_t i = 0; i < vertexOrder.size(); i++) finalVertexOrder.push_back(i);
    
    // Sequential edge order after reordering
    vector<int> finalEdgeOrder;
    for (size_t i = 0; i < tails.size(); i++)
        finalEdgeOrder.push_back(i);
        
    // Build compressed arrays
    vector<DirVertex> vertexSet;
    vector<int> vOutSet;
    vector<int> vInSet;
    vector<DirHyperedge> hyperedgeSet;
    vector<int> tailSet;
    vector<int> headSet;
    
    writeCompressedVertices(outputPath, datasetName,
                           finalVertexOrder, newVertexOut, newVertexIn,
                           vertexSet, vOutSet, vInSet);
                           
    writeCompressedHyperedges(outputPath, datasetName,
                             finalEdgeOrder, tails, heads,
                             hyperedgeSet, tailSet, headSet);
                             
    outputDirGraph(outputPath, datasetName,
                   vertexSet, vOutSet, vInSet,
                   hyperedgeSet, tailSet, headSet);
                   
#pragma omp critical
    {
        cout << "  Output: " << vertexSet.size() << " vertices, "
             << hyperedgeSet.size() << " hyperedges" << endl;
        cout << "  vOutSet: " << vOutSet.size() << ", vInSet: " << vInSet.size() << endl;
        cout << "  tailSet: " << tailSet.size() << ", headSet: " << headSet.size() << endl;
        cout << "  Done!" << endl;
    }
}

int main(int argc, char* argv[])
{
    string inputPath = "../data/";
    string outputPath = "../result/reorderDirHyperedges/";
    DirReorderConfig config;
    vector<string> customDatasets;
    
    // Parse command line arguments
    int positionalCount = 0;
    for (int i = 1; i < argc; i++)
    {
        string arg = argv[i];
        if (arg == "--w" && i + 1 < argc)
            config.w = stoi(argv[++i]);
        else if (arg == "--alpha2" && i + 1 < argc)
            config.alpha2 = stod(argv[++i]);
        else if (arg == "--beta2" && i + 1 < argc)
            config.beta2 = stod(argv[++i]);
        else if (arg == "--eta2" && i + 1 < argc)
            config.eta2 = stod(argv[++i]);
        else if (arg == "--zeta2" && i + 1 < argc)
            config.zeta2 = stod(argv[++i]);
        else if (arg[0] != '-')
        {
            if (positionalCount == 0) inputPath = arg;
            else if (positionalCount == 1) outputPath = arg;
            else customDatasets.push_back(arg);
            positionalCount++;
        }
    }
    
    if (inputPath.back() != '/')
        inputPath += "/";
    if (outputPath.back() != '/')
        outputPath += "/";
        
    cout << "Configuration: w=" << config.w
         << " alpha2=" << config.alpha2
         << " beta2=" << config.beta2
         << " eta2=" << config.eta2
         << " zeta2=" << config.zeta2 << endl;
    
    // Use custom datasets if provided, otherwise use defaults
    vector<string> datasets = customDatasets.empty() ? 
        vector<string>{"test_small", "test_medium"} : customDatasets;
    
    // Process datasets in parallel
#pragma omp parallel for
    for (int i = 0; i < int(datasets.size()); i++)
    {
        reorderHyperedges(datasets[i], inputPath, outputPath, config);
    }
    
    cout << "All done!" << endl;
    return 0;
}
