#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <unordered_map>
#include <omp.h>
#include "../../include/dirHypergraphUtils.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#endif

using namespace std;

void compressUnordered(const string &datasetName,
                       const string &inputPath,
                       const string &outputPath)
{
#pragma omp critical
    cout << "Processing " << datasetName << "..." << endl;
    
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
    
    // Create natural orderings (no reordering)
    vector<int> vertexOrder;
    set<int> allVertices;
    for (const auto &p : vertexOut)
        allVertices.insert(p.first);
    for (const auto &p : vertexIn)
        allVertices.insert(p.first);
    for (int v : allVertices)
        vertexOrder.push_back(v);
    
    vector<int> edgeOrder;
    for (size_t i = 0; i < tails.size(); i++)
        edgeOrder.push_back(i);
        
    // Remap vertex IDs to 0...V-1
    unordered_map<int, int> oldToNewV;
    for (size_t i = 0; i < vertexOrder.size(); i++)
        oldToNewV[vertexOrder[i]] = i;
        
    for (auto &tail : tails)
    {
        for (auto &v : tail)
            if (oldToNewV.find(v) != oldToNewV.end()) v = oldToNewV[v];
    }
    for (auto &head : heads)
    {
        for (auto &v : head)
            if (oldToNewV.find(v) != oldToNewV.end()) v = oldToNewV[v];
    }
    
    // Rebuild vertex incident lists with remapped vertex IDs
    unordered_map<int, vector<int>> newVertexOut;
    unordered_map<int, vector<int>> newVertexIn;
    for (size_t e = 0; e < tails.size(); e++)
    {
        for (int v : tails[e])
            newVertexOut[v].push_back(e);
        for (int v : heads[e])
            newVertexIn[v].push_back(e);
    }
    
    vector<int> finalVertexOrder;
    for (size_t i = 0; i < vertexOrder.size(); i++) finalVertexOrder.push_back(i);
        
    // Build compressed arrays
    vector<DirVertex> vertexSet;
    vector<int> vOutSet;
    vector<int> vInSet;
    vector<DirHyperedge> hyperedgeSet;
    vector<int> tailSet;
    vector<int> headSet;
    
    DirReorderConfig config;
    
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

// Get all files in directory (cross-platform)
vector<string> getFilesInDirectory(const string &path)
{
    vector<string> files;
    
#ifdef _WIN32
    // Windows implementation
    string search_path = path + "*";
    WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA(search_path.c_str(), &fd);
    
    if (hFind != INVALID_HANDLE_VALUE)
    {
        do
        {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
            {
                string filename = fd.cFileName;
                if (filename.find("test_") == 0)  // Only test files
                    files.push_back(filename);
            }
        } while (FindNextFileA(hFind, &fd));
        FindClose(hFind);
    }
#else
    // Unix/Linux implementation
    DIR *dir = opendir(path.c_str());
    if (dir)
    {
        struct dirent *entry;
        while ((entry = readdir(dir)) != nullptr)
        {
            string filename = entry->d_name;
            if (filename.find("test_") == 0)
                files.push_back(filename);
        }
        closedir(dir);
    }
#endif
    
    sort(files.begin(), files.end());
    return files;
}

int main(int argc, char* argv[])
{
    string inputPath = "../data/";
    string outputPath = "../result/compressDirUnordering/";
    
    // Parse command line arguments
    int positionalCount = 0;
    vector<string> customDatasets;
    for (int i = 1; i < argc; i++)
    {
        string arg = argv[i];
        if (arg[0] != '-')
        {
            if (positionalCount == 0) inputPath = arg;
            else if (positionalCount == 1) outputPath = arg;
            else customDatasets.push_back(arg);
            positionalCount++;
        }
    }
    
    if (inputPath.back() != '/' && inputPath.back() != '\\')
        inputPath += "/";
    if (outputPath.back() != '/' && outputPath.back() != '\\')
        outputPath += "/";
        
    // Get datasets
    vector<string> datasets = customDatasets;
    if (datasets.empty())
    {
        // Auto-discover datasets in input directory
        datasets = getFilesInDirectory(inputPath);
        if (datasets.empty())
        {
            // Fallback to defaults
            datasets = {"test_small", "test_medium"};
        }
    }
    
    cout << "Found " << datasets.size() << " dataset(s) to process" << endl;
    
    // Process datasets in parallel
#pragma omp parallel for
    for (int i = 0; i < int(datasets.size()); i++)
    {
        compressUnordered(datasets[i], inputPath, outputPath);
    }
    
    cout << "All done!" << endl;
    return 0;
}

