#ifndef DIRHYPERGRAPHUTILS_H
#define DIRHYPERGRAPHUTILS_H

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
#include <cstdio>

using namespace std;

// ============================================================================
// Data Structures for Directed Hypergraphs
// ============================================================================
#include "dirTypes.h"

// Configuration parameters
struct DirReorderConfig
{
    int w = 16;                  // Window size (cache line elements)
    double alpha = 1.0;          // Weight for coOut (vertex similarity)
    double beta = 1.0;           // Weight for coIn (vertex similarity)
    double gamma = 1.0;          // Weight for forward 2-hop (vertex similarity)
    double delta = 1.0;          // Weight for backward 2-hop (vertex similarity)
    double alpha2 = 1.0;         // Weight for tail-tail overlap (hyperedge similarity)
    double beta2 = 1.0;          // Weight for head-head overlap (hyperedge similarity)
    double eta2 = 1.0;           // Weight for tail-head coupling (hyperedge similarity)
    double zeta2 = 1.0;          // Weight for head-tail coupling (hyperedge similarity)
};

// ============================================================================
// Data Loading Functions
// ============================================================================

// Load directed hypergraph from raw format
// Format: each line has "E<id> T: v1 v2 ... H: v3 v4 ..."
void loadDirHypergraph(const string &filename,
                       vector<vector<int>> &tails,
                       vector<vector<int>> &heads,
                       unordered_map<int, vector<int>> &vertexOut,
                       unordered_map<int, vector<int>> &vertexIn)
{
    ifstream fin(filename, ios::in);
    if (!fin.is_open())
    {
        cerr << "Error: Cannot open file " << filename << endl;
        return;
    }
    int edgeCount = 0;
    
    string line;
    while (getline(fin, line))
    {
        if (line.empty())
            continue;
            
        istringstream ss(line);
        string token;
        vector<int> tail, head;
        bool inTail = false;
        bool inHead = false;
        
        while (ss >> token)
        {
            if (token == "T:" || token == "t:")
            {
                inTail = true;
                inHead = false;
                continue;
            }
            else if (token == "H:" || token == "h:")
            {
                inTail = false;
                inHead = true;
                continue;
            }
            
            int v;
            try {
                v = stoi(token);
            } catch (...) {
                continue;
            }
            if (inTail)
            {
                if (find(tail.begin(), tail.end(), v) == tail.end())
                    tail.push_back(v);
            }
            else if (inHead)
            {
                if (find(head.begin(), head.end(), v) == head.end())
                    head.push_back(v);
            }
        }
        
        if (tail.empty() && head.empty())
            continue;
            
        tails.push_back(tail);
        heads.push_back(head);
        
        // Build vertex incident lists
        for (int v : tail)
            vertexOut[v].push_back(edgeCount);
        for (int v : head)
            vertexIn[v].push_back(edgeCount);
            
        edgeCount++;
    }
    fin.close();
    
    // Sort all tails and heads arrays to enable fast intersection
    for (auto &tail : tails)
        sort(tail.begin(), tail.end());
    for (auto &head : heads)
        sort(head.begin(), head.end());
}

// ============================================================================
// Similarity Functions
// ============================================================================

// Compute set intersection size
int intersectionSize(const vector<int> &a, const vector<int> &b)
{
    int count = 0;
    size_t i = 0, j = 0;
    while (i < a.size() && j < b.size())
    {
        if (a[i] < b[j])
            i++;
        else if (a[i] > b[j])
            j++;
        else
        {
            count++;
            i++;
            j++;
        }
    }
    return count;
}

// Compute coOut: number of shared outgoing hyperedges
int computeCoOut(int u, int v,
                 const unordered_map<int, vector<int>> &vertexOut)
{
    auto itU = vertexOut.find(u);
    auto itV = vertexOut.find(v);
    if (itU == vertexOut.end() || itV == vertexOut.end())
        return 0;
    return intersectionSize(itU->second, itV->second);
}

// Compute coIn: number of shared incoming hyperedges
int computeCoIn(int u, int v,
                const unordered_map<int, vector<int>> &vertexIn)
{
    auto itU = vertexIn.find(u);
    auto itV = vertexIn.find(v);
    if (itU == vertexIn.end() || itV == vertexIn.end())
        return 0;
    return intersectionSize(itU->second, itV->second);
}

// Compute forward 2-hop: u in Tail(e1), x in Head(e1), x in Tail(e2), v in Head(e2)
int computeForward2Hop(int u, int v,
                       const unordered_map<int, vector<int>> &vertexOut,
                       const unordered_map<int, vector<int>> &vertexIn,
                       const vector<vector<int>> &tails,
                       const vector<vector<int>> &heads)
{
    auto itU = vertexOut.find(u);
    if (itU == vertexOut.end())
        return 0;
        
    int count = 0;
    unordered_map<int, int> intermediates_count;
    
    // For each hyperedge e1 where u is in Tail
    for (int e1 : itU->second)
    {
        // For each vertex x in Head(e1)
        for (int x : heads[e1])
        {
            intermediates_count[x]++;
        }
    }
    
    // For each intermediate vertex x
    for (const auto &pair : intermediates_count)
    {
        int x = pair.first;
        int freq = pair.second;
        auto itX = vertexOut.find(x);
        if (itX == vertexOut.end())
            continue;
            
        // For each hyperedge e2 where x is in Tail
        for (int e2 : itX->second)
        {
            // Check if v is in Head(e2) (using binary search for O(log N) lookup)
            if (binary_search(heads[e2].begin(), heads[e2].end(), v))
                count += freq;
        }
    }
    
    return count;
}

// Compute backward 2-hop: u in Head(e1), x in Tail(e1), x in Head(e2), v in Tail(e2)
int computeBackward2Hop(int u, int v,
                        const unordered_map<int, vector<int>> &vertexOut,
                        const unordered_map<int, vector<int>> &vertexIn,
                        const vector<vector<int>> &tails,
                        const vector<vector<int>> &heads)
{
    auto itU = vertexIn.find(u);
    if (itU == vertexIn.end())
        return 0;
        
    int count = 0;
    unordered_map<int, int> intermediates_count;
    
    // For each hyperedge e1 where u is in Head
    for (int e1 : itU->second)
    {
        // For each vertex x in Tail(e1)
        for (int x : tails[e1])
        {
            intermediates_count[x]++;
        }
    }
    
    // For each intermediate vertex x
    for (const auto &pair : intermediates_count)
    {
        int x = pair.first;
        int freq = pair.second;
        auto itX = vertexIn.find(x);
        if (itX == vertexIn.end())
            continue;
            
        // For each hyperedge e2 where x is in Head
        for (int e2 : itX->second)
        {
            // Check if v is in Tail(e2) (using binary search for O(log N) lookup)
            if (binary_search(tails[e2].begin(), tails[e2].end(), v))
                count += freq;
        }
    }
    
    return count;
}

// Direction-aware vertex similarity
double vertexSimilarity(int u, int v,
                        const unordered_map<int, vector<int>> &vertexOut,
                        const unordered_map<int, vector<int>> &vertexIn,
                        const vector<vector<int>> &tails,
                        const vector<vector<int>> &heads,
                        const DirReorderConfig &config)
{
    double coOut = computeCoOut(u, v, vertexOut);
    double coIn = computeCoIn(u, v, vertexIn);
    double fwd2hop = computeForward2Hop(u, v, vertexOut, vertexIn, tails, heads);
    double bwd2hop = computeBackward2Hop(u, v, vertexOut, vertexIn, tails, heads);
    
    return config.alpha * coOut + config.beta * coIn +
           config.gamma * fwd2hop + config.delta * bwd2hop;
}

// Hyperedge similarity
double hyperedgeSimilarity(int e, int f,
                           const vector<vector<int>> &tails,
                           const vector<vector<int>> &heads,
                           const DirReorderConfig &config)
{
    int tailOverlap = intersectionSize(tails[e], tails[f]);
    int headOverlap = intersectionSize(heads[e], heads[f]);
    int tailHeadCoupling = intersectionSize(tails[e], heads[f]);
    int headTailCoupling = intersectionSize(heads[e], tails[f]);
    
    return config.alpha2 * tailOverlap + config.beta2 * headOverlap +
           config.eta2 * tailHeadCoupling + config.zeta2 * headTailCoupling;
}

// ============================================================================
// Compression and Output Functions
// ============================================================================

// Helper: Compute max overlap between suffix of text and prefix of pattern in O(L)
inline int computeMaxOverlap(const vector<int>& text, const vector<int>& pattern)
{
    if (pattern.empty() || text.empty()) return 0;
    
    int m = pattern.size();
    vector<int> lps(m, 0);
    int len = 0;
    int i = 1;
    while (i < m) {
        if (pattern[i] == pattern[len]) {
            len++;
            lps[i] = len;
            i++;
        } else {
            if (len != 0) {
                len = lps[len - 1];
            } else {
                lps[i] = 0;
                i++;
            }
        }
    }
    
    int n = text.size();
    int start = max(0, n - m);
    int j = 0;
    for (int k = start; k < n; k++) {
        while (j > 0 && text[k] != pattern[j]) {
            j = lps[j - 1];
        }
        if (text[k] == pattern[j]) {
            j++;
        }
    }
    return j;
}

// Write compressed vertex arrays (Standard CSR with safe suffix-prefix overlap)
void writeCompressedVertices(const string &outputPath, const string &datasetName,
                             const vector<int> &vertexOrder,
                             const unordered_map<int, vector<int>> &vertexOut,
                             const unordered_map<int, vector<int>> &vertexIn,
                             vector<DirVertex> &vertexSet,
                             vector<int> &vOutSet,
                             vector<int> &vInSet)
{
    vertexSet.clear();
    vOutSet.clear();
    vInSet.clear();
    
    vertexSet.resize(vertexOrder.size());
    
    for (size_t i = 0; i < vertexOrder.size(); i++)
    {
        int v = vertexOrder[i];
        vertexSet[i].ID = i; // New ID after reordering
        
        // Handle outgoing edges
        auto itOut = vertexOut.find(v);
        vector<int> curOut;
        if (itOut != vertexOut.end())
        {
            curOut = itOut->second;
            sort(curOut.begin(), curOut.end());
        }
        
        int max_k_out = 0;
        if (i > 0 && !curOut.empty())
        {
            max_k_out = computeMaxOverlap(vOutSet, curOut);
        }
        
        vertexSet[i].outPosStart = vOutSet.size() - max_k_out;
        for (size_t j = max_k_out; j < curOut.size(); j++)
            vOutSet.push_back(curOut[j]);
        vertexSet[i].outPosEnd = vOutSet.size();
        
        // Handle incoming edges
        auto itIn = vertexIn.find(v);
        vector<int> curIn;
        if (itIn != vertexIn.end())
        {
            curIn = itIn->second;
            sort(curIn.begin(), curIn.end());
        }
        
        int max_k_in = 0;
        if (i > 0 && !curIn.empty())
        {
            max_k_in = computeMaxOverlap(vInSet, curIn);
        }
        
        vertexSet[i].inPosStart = vInSet.size() - max_k_in;
        for (size_t j = max_k_in; j < curIn.size(); j++)
            vInSet.push_back(curIn[j]);
        vertexSet[i].inPosEnd = vInSet.size();
    }
}

// Write compressed hyperedge arrays (Standard CSR with safe suffix-prefix overlap)
void writeCompressedHyperedges(const string &outputPath, const string &datasetName,
                               const vector<int> &edgeOrder,
                               const vector<vector<int>> &tails,
                               const vector<vector<int>> &heads,
                               vector<DirHyperedge> &hyperedgeSet,
                               vector<int> &tailSet,
                               vector<int> &headSet)
{
    hyperedgeSet.clear();
    tailSet.clear();
    headSet.clear();
    
    hyperedgeSet.resize(edgeOrder.size());
    
    for (size_t i = 0; i < edgeOrder.size(); i++)
    {
        int e = edgeOrder[i];
        hyperedgeSet[i].ID = i; // New ID after reordering
        
        // Handle tail
        vector<int> curTail = tails[e];
        sort(curTail.begin(), curTail.end());
        
        int max_k_tail = 0;
        if (i > 0 && !curTail.empty())
        {
            max_k_tail = computeMaxOverlap(tailSet, curTail);
        }
        
        hyperedgeSet[i].tailPosStart = tailSet.size() - max_k_tail;
        for (size_t j = max_k_tail; j < curTail.size(); j++)
            tailSet.push_back(curTail[j]);
        hyperedgeSet[i].tailPosEnd = tailSet.size();
        
        // Handle head
        vector<int> curHead = heads[e];
        sort(curHead.begin(), curHead.end());
        
        int max_k_head = 0;
        if (i > 0 && !curHead.empty())
        {
            max_k_head = computeMaxOverlap(headSet, curHead);
        }
        
        hyperedgeSet[i].headPosStart = headSet.size() - max_k_head;
        for (size_t j = max_k_head; j < curHead.size(); j++)
            headSet.push_back(curHead[j]);
        hyperedgeSet[i].headPosEnd = headSet.size();
    }
}

// Output all arrays to disk
void outputDirGraph(const string &outputPath, const string &datasetName,
                    const vector<DirVertex> &vertexSet,
                    const vector<int> &vOutSet,
                    const vector<int> &vInSet,
                    const vector<DirHyperedge> &hyperedgeSet,
                    const vector<int> &tailSet,
                    const vector<int> &headSet)
{
    auto handleError = [&](const string& suffix) {
        cerr << "Error: Cannot write to " << outputPath << datasetName << suffix << "\n";
        remove((outputPath + datasetName + "-vertexSet").c_str());
        remove((outputPath + datasetName + "-vOutSet").c_str());
        remove((outputPath + datasetName + "-vInSet").c_str());
        remove((outputPath + datasetName + "-hyperedgeSet").c_str());
        remove((outputPath + datasetName + "-tailSet").c_str());
        remove((outputPath + datasetName + "-headSet").c_str());
    };

    ofstream fout(outputPath + datasetName + "-vertexSet");
    if (!fout.is_open()) { handleError("-vertexSet"); return; }
    for (const auto &v : vertexSet)
    {
        fout << v.ID << ' ' << v.outPosStart << ' ' << v.outPosEnd << ' '
             << v.inPosStart << ' ' << v.inPosEnd << endl;
    }
    fout.close();
    
    fout.open(outputPath + datasetName + "-vOutSet");
    if (!fout.is_open()) { handleError("-vOutSet"); return; }
    for (int e : vOutSet)
        fout << e << endl;
    fout.close();
    
    fout.open(outputPath + datasetName + "-vInSet");
    if (!fout.is_open()) { handleError("-vInSet"); return; }
    for (int e : vInSet)
        fout << e << endl;
    fout.close();
    
    fout.open(outputPath + datasetName + "-hyperedgeSet");
    if (!fout.is_open()) { handleError("-hyperedgeSet"); return; }
    for (const auto &e : hyperedgeSet)
    {
        fout << e.ID << ' ' << e.tailPosStart << ' ' << e.tailPosEnd << ' '
             << e.headPosStart << ' ' << e.headPosEnd << endl;
    }
    fout.close();
    
    fout.open(outputPath + datasetName + "-tailSet");
    if (!fout.is_open()) { handleError("-tailSet"); return; }
    for (int v : tailSet)
        fout << v << endl;
    fout.close();
    
    fout.open(outputPath + datasetName + "-headSet");
    if (!fout.is_open()) { handleError("-headSet"); return; }
    for (int v : headSet)
        fout << v << endl;
    fout.close();
}

#endif

