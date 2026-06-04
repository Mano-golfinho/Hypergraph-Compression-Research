#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include "../../include/dirHypergraphUtils.h"

using namespace std;

void measureMemory(const string &path, const string &datasetName)
{
    cout << "Measuring memory for " << datasetName << "..." << endl;
    
    vector<DirVertex> vertexSet;
    vector<int> vOutSet;
    vector<int> vInSet;
    vector<DirHyperedge> hyperedgeSet;
    vector<int> tailSet;
    vector<int> headSet;
    
    // Load vertex data
    ifstream fin(path + datasetName + "-vertexSet");
    if (!fin.is_open()) { cerr << "Error: Cannot open " << path + datasetName + "-vertexSet\n"; exit(1); }
    string line;
    while (getline(fin, line))
    {
        if (line == "") continue;
        istringstream ss(line);
        DirVertex v;
        ss >> v.ID >> v.outPosStart >> v.outPosEnd >> v.inPosStart >> v.inPosEnd;
        vertexSet.push_back(v);
    }
    fin.close();
    
    // Load vOutSet
    fin.open(path + datasetName + "-vOutSet");
    if (!fin.is_open()) { cerr << "Error: Cannot open " << path + datasetName + "-vOutSet\n"; exit(1); }
    int a;
    while (fin >> a)
        vOutSet.push_back(a);
    fin.close();
    
    // Load vInSet
    fin.open(path + datasetName + "-vInSet");
    if (!fin.is_open()) { cerr << "Error: Cannot open " << path + datasetName + "-vInSet\n"; exit(1); }
    while (fin >> a)
        vInSet.push_back(a);
    fin.close();
    
    // Load hyperedge data
    fin.open(path + datasetName + "-hyperedgeSet");
    if (!fin.is_open()) { cerr << "Error: Cannot open " << path + datasetName + "-hyperedgeSet\n"; exit(1); }
    while (getline(fin, line))
    {
        if (line == "") continue;
        istringstream ss(line);
        DirHyperedge e;
        ss >> e.ID >> e.tailPosStart >> e.tailPosEnd >> e.headPosStart >> e.headPosEnd;
        hyperedgeSet.push_back(e);
    }
    fin.close();
    
    // Load tailSet
    fin.open(path + datasetName + "-tailSet");
    if (!fin.is_open()) { cerr << "Error: Cannot open " << path + datasetName + "-tailSet\n"; exit(1); }
    while (fin >> a)
        tailSet.push_back(a);
    fin.close();
    
    // Load headSet
    fin.open(path + datasetName + "-headSet");
    if (!fin.is_open()) { cerr << "Error: Cannot open " << path + datasetName + "-headSet\n"; exit(1); }
    while (fin >> a)
        headSet.push_back(a);
    fin.close();
    
    // Calculate memory usage
    size_t vertexSetMem = vertexSet.size() * sizeof(DirVertex);
    size_t vOutSetMem = vOutSet.size() * sizeof(int);
    size_t vInSetMem = vInSet.size() * sizeof(int);
    size_t hyperedgeSetMem = hyperedgeSet.size() * sizeof(DirHyperedge);
    size_t tailSetMem = tailSet.size() * sizeof(int);
    size_t headSetMem = headSet.size() * sizeof(int);
    size_t totalMem = vertexSetMem + vOutSetMem + vInSetMem + 
                      hyperedgeSetMem + tailSetMem + headSetMem;
    
    cout << "  Vertices: " << vertexSet.size() << " (DirVertex = " << sizeof(DirVertex) << " bytes each)" << endl;
    cout << "  Hyperedges: " << hyperedgeSet.size() << " (DirHyperedge = " << sizeof(DirHyperedge) << " bytes each)" << endl;
    cout << "  vOutSet: " << vOutSet.size() << " elements" << endl;
    cout << "  vInSet: " << vInSet.size() << " elements" << endl;
    cout << "  tailSet: " << tailSet.size() << " elements" << endl;
    cout << "  headSet: " << headSet.size() << " elements" << endl;
    cout << "  Total memory: " << totalMem << " bytes (" << (totalMem / 1024.0 / 1024.0) << " MB)" << endl;
    
    // Calculate true logical incidences (uncompressed size) by summing pointer ranges
    size_t trueVOut = 0, trueVIn = 0;
    for (const auto &v : vertexSet) {
        trueVOut += (v.outPosEnd - v.outPosStart);
        trueVIn += (v.inPosEnd - v.inPosStart);
    }
    
    size_t trueTail = 0, trueHead = 0;
    for (const auto &e : hyperedgeSet) {
        trueTail += (e.tailPosEnd - e.tailPosStart);
        trueHead += (e.headPosEnd - e.headPosStart);
    }

    // Calculate realistic AdjList memory footprint (vector overhead is 24 bytes)
    size_t origAdjListMem = (vertexSet.size() * 24 + trueVOut * 4) +
                            (vertexSet.size() * 24 + trueVIn * 4) +
                            (hyperedgeSet.size() * 24 + trueTail * 4) +
                            (hyperedgeSet.size() * 24 + trueHead * 4);
    
    // Fair compression ratio: (Original AdjList Memory) / (Compressed OneDimArray Memory)
    double ratio = (double)origAdjListMem / totalMem;
    
    cout << "  Original memory (AdjList): " << origAdjListMem << " bytes (" << (origAdjListMem / 1024.0 / 1024.0) << " MB)" << endl;
    cout << "  True compression ratio: " << ratio << "x" << endl;
    cout << endl;
}

int main(int argc, char* argv[])
{
    string path = "../result/compressDirUnordering/";
    
    if (argc >= 2)
    {
        path = argv[1];
        if (!path.empty() && path.back() != '/' && path.back() != '\\')
            path += "/";
    }
    
    vector<string> datasets;
    if (argc >= 3)
    {
        for (int i = 2; i < argc; i++)
            datasets.push_back(argv[i]);
    }
    else
    {
        datasets = {"test_small", "test_medium"};
    }
    
    for (const auto &ds : datasets)
    {
        measureMemory(path, ds);
    }
    
    cout << "All done!" << endl;
    return 0;
}

