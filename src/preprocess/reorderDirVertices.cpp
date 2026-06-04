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

void reorderVertices(const string &datasetName,
                     const string &inputPath,
                     const string &outputPath,
                     const DirReorderConfig &config)
{
#pragma omp critical
    cout << "Processing " << datasetName << " (vertex reordering)..." << endl;
    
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
    
    // Reorder vertices using greedy windowed algorithm
#pragma omp critical
    cout << "  Reordering vertices (w=" << config.w << ")..." << endl;
    vector<int> vertexOrder = greedyVertexReorder(tails, heads, vertexOut, vertexIn, config);
    
    // Remap vertex IDs in tails and heads
    unordered_map<int, int> oldToNew;
    for (size_t i = 0; i < vertexOrder.size(); i++)
        oldToNew[vertexOrder[i]] = i;
        
    for (auto &tail : tails)
    {
        for (auto &v : tail)
        {
            if (oldToNew.find(v) != oldToNew.end())
                v = oldToNew[v];
        }
    }
    for (auto &head : heads)
    {
        for (auto &v : head)
        {
            if (oldToNew.find(v) != oldToNew.end())
                v = oldToNew[v];
        }
    }
    
    // Rebuild vertex incident lists with new IDs
    unordered_map<int, vector<int>> newVertexOut;
    unordered_map<int, vector<int>> newVertexIn;
    for (size_t e = 0; e < tails.size(); e++)
    {
        for (int v : tails[e])
            newVertexOut[v].push_back(e);
        for (int v : heads[e])
            newVertexIn[v].push_back(e);
    }
    
    // Natural edge order (no hyperedge reordering)
    vector<int> edgeOrder;
    for (size_t i = 0; i < tails.size(); i++)
        edgeOrder.push_back(i);
        
    // Build compressed arrays
    vector<DirVertex> vertexSet;
    vector<int> vOutSet;
    vector<int> vInSet;
    vector<DirHyperedge> hyperedgeSet;
    vector<int> tailSet;
    vector<int> headSet;
    
    // Sequential vertex order after remapping
    vector<int> finalVertexOrder;
    for (size_t i = 0; i < vertexOrder.size(); i++)
        finalVertexOrder.push_back(i);
    
    writeCompressedVertices(outputPath, datasetName,
                           finalVertexOrder, newVertexOut, newVertexIn,
                           vertexSet, vOutSet, vInSet);
                           
    writeCompressedHyperedges(outputPath, datasetName,
                             edgeOrder, tails, heads,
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
    string outputPath = "../result/reorderDirVertices/";
    DirReorderConfig config;
    vector<string> customDatasets;
    
    // Parse command line arguments
    int positionalCount = 0;
    for (int i = 1; i < argc; i++)
    {
        string arg = argv[i];
        if (arg == "--w" && i + 1 < argc)
            config.w = stoi(argv[++i]);
        else if (arg == "--alpha" && i + 1 < argc)
            config.alpha = stod(argv[++i]);
        else if (arg == "--beta" && i + 1 < argc)
            config.beta = stod(argv[++i]);
        else if (arg == "--gamma" && i + 1 < argc)
            config.gamma = stod(argv[++i]);
        else if (arg == "--delta" && i + 1 < argc)
            config.delta = stod(argv[++i]);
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
         << " alpha=" << config.alpha
         << " beta=" << config.beta
         << " gamma=" << config.gamma
         << " delta=" << config.delta << endl;
    
    // Use custom datasets if provided, otherwise use defaults
    vector<string> datasets = customDatasets.empty() ? 
        vector<string>{"test_small", "test_medium"} : customDatasets;
    
    // Process datasets in parallel
#pragma omp parallel for
    for (int i = 0; i < int(datasets.size()); i++)
    {
        reorderVertices(datasets[i], inputPath, outputPath, config);
    }
    
    cout << "All done!" << endl;
    return 0;
}

