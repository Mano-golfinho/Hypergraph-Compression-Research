#ifndef ONEDIMARRAYDIRTEST_H
#define ONEDIMARRAYDIRTEST_H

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

#include "dirTypes.h"

// Load directed hypergraph from compressed storage
void getDirGraph(const string &path, const string &str,
                 vector<DirVertex> &vertexSet, vector<int> &vOutSet, vector<int> &vInSet,
                 vector<DirHyperedge> &hyperedgeSet, vector<int> &tailSet, vector<int> &headSet)
{
    // Load vertex data with outgoing and incoming incident hyperedges
    ifstream fin(path + str + "-vertexSet");
    if (!fin.is_open()) { cerr << "Error: Cannot open " << path + str + "-vertexSet\n"; exit(1); }
    string line;
    while (getline(fin, line))
    {
        if (line.empty()) continue;
        istringstream ss(line);
        int id, outStart, outEnd, inStart, inEnd;
        ss >> id >> outStart >> outEnd >> inStart >> inEnd;
        DirVertex v;
        v.ID = id;
        v.outPosStart = outStart;
        v.outPosEnd = outEnd;
        v.inPosStart = inStart;
        v.inPosEnd = inEnd;
        vertexSet.push_back(v);
    }
    fin.close();

    // Load vOutSet (outgoing incident hyperedges for each vertex)
    fin.open(path + str + "-vOutSet");
    if (!fin.is_open()) { cerr << "Error: Cannot open " << path + str + "-vOutSet\n"; exit(1); }
    int a;
    while (fin >> a)
    {
        vOutSet.push_back(a);
    }
    fin.close();

    // Load vInSet (incoming incident hyperedges for each vertex)
    fin.open(path + str + "-vInSet");
    if (!fin.is_open()) { cerr << "Error: Cannot open " << path + str + "-vInSet\n"; exit(1); }
    while (fin >> a)
    {
        vInSet.push_back(a);
    }
    fin.close();

    // Load hyperedge data with tail and head vertex sets
    fin.open(path + str + "-hyperedgeSet");
    if (!fin.is_open()) { cerr << "Error: Cannot open " << path + str + "-hyperedgeSet\n"; exit(1); }
    string line2;
    while (getline(fin, line2))
    {
        if (line2.empty()) continue;
        istringstream ss(line2);
        int id, tailStart, tailEnd, headStart, headEnd;
        ss >> id >> tailStart >> tailEnd >> headStart >> headEnd;
        DirHyperedge e;
        e.ID = id;
        e.tailPosStart = tailStart;
        e.tailPosEnd = tailEnd;
        e.headPosStart = headStart;
        e.headPosEnd = headEnd;
        hyperedgeSet.push_back(e);
    }
    fin.close();

    // Load tailSet (tail vertices for each hyperedge)
    fin.open(path + str + "-tailSet");
    if (!fin.is_open()) { cerr << "Error: Cannot open " << path + str + "-tailSet\n"; exit(1); }
    while (fin >> a)
    {
        tailSet.push_back(a);
    }
    fin.close();

    // Load headSet (head vertices for each hyperedge)
    fin.open(path + str + "-headSet");
    if (!fin.is_open()) { cerr << "Error: Cannot open " << path + str + "-headSet\n"; exit(1); }
    while (fin >> a)
    {
        headSet.push_back(a);
    }
    fin.close();
}

// Compute function to be defined by applications
void computeDir(vector<DirVertex> &vertexSet, vector<int> &vOutSet, vector<int> &vInSet,
                vector<DirHyperedge> &hyperedgeSet, vector<int> &tailSet, vector<int> &headSet);

// Solve wrapper for timing
double solveDir(const string &path, const string &str)
{
    vector<DirVertex> vertexSet;
    vector<int> vOutSet;
    vector<int> vInSet;
    vector<DirHyperedge> hyperedgeSet;
    vector<int> tailSet;
    vector<int> headSet;
    
    getDirGraph(path, str, vertexSet, vOutSet, vInSet, hyperedgeSet, tailSet, headSet);
    
    auto t1 = std::chrono::steady_clock::now();
    computeDir(vertexSet, vOutSet, vInSet, hyperedgeSet, tailSet, headSet);
    auto t2 = std::chrono::steady_clock::now();
    double dr_ns = std::chrono::duration<double, std::nano>(t2 - t1).count();
    return dr_ns;
}

// Auto-detect datasets in directory
std::vector<std::string> findDatasets(const std::string &path)
{
    std::vector<std::string> datasets;
    std::set<std::string> uniqueNames;
    
    // Try to find -vertexSet files to identify datasets
#ifdef _WIN32
    // Windows implementation
    WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA((path + "*-vertexSet").c_str(), &fd);
    if (hFind != INVALID_HANDLE_VALUE)
    {
        do
        {
            std::string filename = fd.cFileName;
            size_t pos = filename.find("-vertexSet");
            if (pos != std::string::npos)
            {
                std::string name = filename.substr(0, pos);
                uniqueNames.insert(name);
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
            size_t pos = filename.find("-vertexSet");
            if (pos != std::string::npos)
            {
                std::string name = filename.substr(0, pos);
                uniqueNames.insert(name);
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

// Main entry point for directed applications
int runOneDimArrayBenchmark(int argc, char* argv[])
{
    if (argc < 2)
    {
        cout << "Usage: " << argv[0] << " <compressed_dir>" << endl;
        return 1;
    }
    
    string path = argv[1];
    if (path.back() != '/' && path.back() != '\\')
        path += "/";
    
    // Auto-detect datasets or use provided list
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
        files = findDatasets(path);
        if (files.empty())
        {
            // Fallback to default datasets
            files = {"test_small", "test_medium"};
        }
    }
    
    cout << "Found " << files.size() << " dataset(s) to process:" << endl;
    for (const auto& f : files)
        cout << "  - " << f << endl;
    cout << endl;
    
    vector<double> exec_times(files.size(), 0);
    
    #pragma omp parallel for
    for (int i = 0; i < int(files.size()); i++)
    {
        exec_times[i] = solveDir(path, files[i]);
    }
    
    for (size_t i = 0; i < files.size(); i++)
    {
        cout << files[i] << ": " << exec_times[i] << " ns" << endl;
    }
    cout << "All done!" << endl;
    
    return 0;
}

#endif

