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

void reorderBoth(const string &datasetName,
                 const string &inputPath,
                 const string &outputPath,
                 const DirReorderConfig &config,
                 int iterations)
{
#pragma omp critical
    cout << "Processing " << datasetName << " (alternating vertex+hyperedge reordering)..." << endl;
    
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
    
    // Apply alternating reordering
#pragma omp critical
    cout << "  Alternating reordering (iterations=" << iterations << ", w=" << config.w << ")..." << endl;
    auto orders = alternatingReorder(tails, heads, vertexOut, vertexIn, config, iterations);
    vector<int> vertexOrder = orders.first;
    vector<int> edgeOrder = orders.second;
    
    // Note: alternatingReorder already remapped vertex IDs to 0...V-1
    // and physically reordered tails, heads, vertexOut, and vertexIn arrays in-place!
    
    // Create trivial sequential orders for output phase
    vector<int> finalVertexOrder;
    for (size_t i = 0; i < vertexOrder.size(); i++) finalVertexOrder.push_back(i);
    vector<int> finalEdgeOrder;
    for (size_t i = 0; i < edgeOrder.size(); i++) finalEdgeOrder.push_back(i);
    
    // Build compressed arrays
    vector<DirVertex> vertexSet;
    vector<int> vOutSet;
    vector<int> vInSet;
    vector<DirHyperedge> hyperedgeSet;
    vector<int> tailSet;
    vector<int> headSet;
    
    writeCompressedVertices(outputPath, datasetName,
                           finalVertexOrder, vertexOut, vertexIn,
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
    string outputPath = "../result/reorderDirBoth/";
    DirReorderConfig config;
    int iterations = 3;
    vector<string> customDatasets;
    
    // Parse command line arguments
    int positionalCount = 0;
    for (int i = 1; i < argc; i++)
    {
        string arg = argv[i];
        if (arg == "--w" && i + 1 < argc)
            config.w = stoi(argv[++i]);
        else if (arg == "--iters" && i + 1 < argc)
            iterations = stoi(argv[++i]);
        else if (arg == "--alpha" && i + 1 < argc)
            config.alpha = stod(argv[++i]);
        else if (arg == "--beta" && i + 1 < argc)
            config.beta = stod(argv[++i]);
        else if (arg == "--gamma" && i + 1 < argc)
            config.gamma = stod(argv[++i]);
        else if (arg == "--delta" && i + 1 < argc)
            config.delta = stod(argv[++i]);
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
        
    cout << "Configuration: w=" << config.w << " iters=" << iterations << endl;
    cout << "  Vertex weights: alpha=" << config.alpha
         << " beta=" << config.beta
         << " gamma=" << config.gamma
         << " delta=" << config.delta << endl;
    cout << "  Hyperedge weights: alpha2=" << config.alpha2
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
        reorderBoth(datasets[i], inputPath, outputPath, config, iterations);
    }
    
    cout << "All done!" << endl;
    return 0;
}

