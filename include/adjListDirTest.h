#ifndef ADJLISTDIRTEST_H
#define ADJLISTDIRTEST_H

#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <queue>
#include <chrono>
#include <map>
#include <climits>
#include <algorithm>
#include <random>
#include <thread>
#include <mutex>
#include <omp.h>

// For directory operations
#ifdef _WIN32
#include <windows.h>
#else
#include <dirent.h>
#endif

using namespace std;

// Directed hypergraph adjacency list representation
// hyperEdgeTail[i] = list of tail vertices for hyperedge i
// hyperEdgeHead[i] = list of head vertices for hyperedge i
// vertexOut[v] = list of outgoing hyperedge IDs (v is in tail)
// vertexIn[v] = list of incoming hyperedge IDs (v is in head)

void getDirGraph(const string &path, const string &datasetName,
                 vector<vector<int>> &hyperEdgeTail,
                 vector<vector<int>> &hyperEdgeHead,
                 vector<vector<int>> &vertexOut,
                 vector<vector<int>> &vertexIn)
{
    string filename = path + datasetName;
    ifstream fin(filename, ios::in);
    if (!fin.is_open())
    {
        cerr << "Error: Cannot open file " << filename << endl;
        exit(1);
    }
    
    int edgeCount = 0;
    unordered_map<int, vector<int>> tmpVertexOut;
    unordered_map<int, vector<int>> tmpVertexIn;
    
    unordered_map<int, int> idMap;
    int nextId = 0;
    auto getMappedId = [&](int oldId) {
        if (idMap.find(oldId) == idMap.end()) {
            idMap[oldId] = nextId++;
        }
        return idMap[oldId];
    };
    
    string line;
    while (getline(fin, line))
    {
        if (line.empty())
            continue;
            
        // Parse: T: v1 v2 ... H: u1 u2 ...
        istringstream ss(line);
        string token;
        vector<int> tail, head;
        bool isTail = false, isHead = false;
        
        while (ss >> token)
        {
            if (token == "T:" || token == "t:")
            {
                isTail = true;
                isHead = false;
                continue;
            }
            else if (token == "H:" || token == "h:")
            {
                isTail = false;
                isHead = true;
                continue;
            }
            
            int v;
            try {
                v = stoi(token);
            } catch (...) {
                continue;
            }
            
            v = getMappedId(v);
            
            if (isTail)
            {
                if (find(tail.begin(), tail.end(), v) == tail.end())
                {
                    tail.push_back(v);
                    tmpVertexOut[v].push_back(edgeCount);
                }
            }
            else if (isHead)
            {
                if (find(head.begin(), head.end(), v) == head.end())
                {
                    head.push_back(v);
                    tmpVertexIn[v].push_back(edgeCount);
                }
            }
        }
        
        if (tail.empty() && head.empty())
            continue;
        
        hyperEdgeTail.push_back(tail);
        hyperEdgeHead.push_back(head);
        edgeCount++;
    }
    fin.close();
    
    // Resize vertex arrays
    vertexOut.resize(nextId);
    vertexIn.resize(nextId);
    
    // Copy from maps to vectors
    for (auto &info : tmpVertexOut)
        vertexOut[info.first] = info.second;
    for (auto &info : tmpVertexIn)
        vertexIn[info.first] = info.second;
}

// Algorithm-specific compute function (to be implemented by each algorithm)
void computeDir(vector<vector<int>> &hyperEdgeTail,
                vector<vector<int>> &hyperEdgeHead,
                vector<vector<int>> &vertexOut,
                vector<vector<int>> &vertexIn);

// Solve wrapper for timing
double solveDirAdjList(const string &path, const string &datasetName)
{
    vector<vector<int>> hyperEdgeTail;
    vector<vector<int>> hyperEdgeHead;
    vector<vector<int>> vertexOut;
    vector<vector<int>> vertexIn;
    
    getDirGraph(path, datasetName, hyperEdgeTail, hyperEdgeHead, vertexOut, vertexIn);
    
    auto t1 = std::chrono::steady_clock::now();
    computeDir(hyperEdgeTail, hyperEdgeHead, vertexOut, vertexIn);
    auto t2 = std::chrono::steady_clock::now();
    double dr_ns = std::chrono::duration<double, std::nano>(t2 - t1).count();
    return dr_ns;
}

// Auto-detect datasets in directory
std::vector<std::string> findDatasetsAdjList(const std::string &path)
{
    std::vector<std::string> datasets;
    std::set<std::string> uniqueNames;
    
#ifdef _WIN32
    // Windows implementation
    WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA((path + "*").c_str(), &fd);
    if (hFind != INVALID_HANDLE_VALUE)
    {
        do
        {
            std::string filename = fd.cFileName;
            if (filename != "." && filename != ".." && 
                filename.find('.') == std::string::npos)
            {
                uniqueNames.insert(filename);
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
            std::string filename = entry->d_name;
            if (filename != "." && filename != ".." && 
                filename.find('.') == std::string::npos)
            {
                uniqueNames.insert(filename);
            }
        }
        closedir(dir);
    }
#endif
    
    // Convert set to vector and sort
    datasets.assign(uniqueNames.begin(), uniqueNames.end());
    std::sort(datasets.begin(), datasets.end());
    return datasets;
}

// Main entry point
int runAdjListBenchmark(int argc, char* argv[])
{
    if (argc < 2)
    {
        cout << "Usage: " << argv[0] << " <data_dir> [dataset1 dataset2 ...]" << endl;
        return 1;
    }
    
    string path = argv[1];
    if (path.back() != '/' && path.back() != '\\')
        path += "/";
    
    // Get dataset list
    std::vector<std::string> files;
    if (argc >= 3)
    {
        // Use provided dataset names
        for (int i = 2; i < argc; i++)
            files.push_back(argv[i]);
    }
    else
    {
        // Auto-detect from directory
        files = findDatasetsAdjList(path);
        if (files.empty())
        {
            files = {"test_small", "test_medium"};
        }
    }
    
    cout << "AdjList: Found " << files.size() << " dataset(s) to process:" << endl;
    for (const auto& f : files)
        cout << "  - " << f << endl;
    cout << endl;
    
    vector<double> exec_times(files.size(), 0);
    
    #pragma omp parallel for
    for (int i = 0; i < int(files.size()); i++)
    {
        try {
            exec_times[i] = solveDirAdjList(path, files[i]);
        } catch (const std::exception& e) {
            #pragma omp critical
            {
                std::cerr << "Dataset " << files[i] << " failed: " << e.what() << std::endl;
            }
            exec_times[i] = -1;
        }
    }
    
    for (size_t i = 0; i < files.size(); i++)
    {
        cout << files[i] << ": " << exec_times[i] << " ns" << endl;
    }
    cout << "All done!" << endl;
    
    return 0;
}

#endif

