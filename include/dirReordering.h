#ifndef DIRREORDERING_H
#define DIRREORDERING_H

#include "dirHypergraphUtils.h"
#include <set>

using namespace std;

#include <cmath>

// ============================================================================
// Windowed Greedy Reordering Algorithm
// ============================================================================

// Priority queue comparator for reordering
struct ReorderCmp
{
    bool operator()(const pair<int, double> &a, const pair<int, double> &b) const
    {
        if (a.second != b.second)
            return a.second > b.second;
        return a.first < b.first;
    }
};

// Greedy vertex reordering with windowed similarity
vector<int> greedyVertexReorder(const vector<vector<int>> &tails,
                                const vector<vector<int>> &heads,
                                const unordered_map<int, vector<int>> &vertexOut,
                                const unordered_map<int, vector<int>> &vertexIn,
                                const DirReorderConfig &config)
{
    vector<int> order;
    unordered_map<int, bool> visited;
    unordered_map<int, double> scores;
    set<pair<int, double>, ReorderCmp> remainSet;
    
    // Initialize all vertices
    for (const auto &p : vertexOut)
        visited[p.first] = false;
    for (const auto &p : vertexIn)
        visited[p.first] = false;
        
    // Pick seed vertex with largest degree
    int seed = -1;
    int maxDeg = -1;
    set<int> allVertices;
    for (const auto &p : vertexOut) allVertices.insert(p.first);
    for (const auto &p : vertexIn)  allVertices.insert(p.first);
    
    for (int v : allVertices)
    {
        int deg = 0;
        auto itOut = vertexOut.find(v);
        if (itOut != vertexOut.end())
            deg += itOut->second.size();
        auto itIn = vertexIn.find(v);
        if (itIn != vertexIn.end())
            deg += itIn->second.size();
        if (deg > maxDeg)
        {
            maxDeg = deg;
            seed = v;
        }
    }
    
    if (seed == -1)
        return order;
        
    // Add seed to order
    order.push_back(seed);
    visited[seed] = true;
    
    // Initialize scores for all vertices
    for (const auto &p : visited)
    {
        if (!p.second)
        {
            scores[p.first] = 0.0;
            remainSet.insert(make_pair(p.first, 0.0));
        }
    }
    
    // Greedy loop
    while (!remainSet.empty())
    {
        int lastIdx = order.size() - 1;
        
        // Update scores based on the most recent vertex added
        if (lastIdx >= 0)
        {
            int v = order[lastIdx];
            
            // Find affected vertices
            unordered_set<int> affected;
            auto itOut = vertexOut.find(v);
            if (itOut != vertexOut.end()) {
                for (int e : itOut->second) {
                    for (int u : tails[e]) affected.insert(u);
                    for (int x : heads[e]) {
                        auto itX = vertexOut.find(x);
                        if (itX != vertexOut.end()) for (int e1 : itX->second) for (int u : heads[e1]) affected.insert(u);
                    }
                }
            }
            auto itIn = vertexIn.find(v);
            if (itIn != vertexIn.end()) {
                for (int e : itIn->second) {
                    for (int u : heads[e]) affected.insert(u);
                    for (int x : tails[e]) {
                        auto itX = vertexIn.find(x);
                        if (itX != vertexIn.end()) for (int e1 : itX->second) for (int u : tails[e1]) affected.insert(u);
                    }
                }
            }
            
            // Update only affected remaining vertices with contribution from v
            unordered_map<int, double> updates;
            for (int u : affected)
            {
                if (remainSet.find(make_pair(u, scores[u])) != remainSet.end())
                {
                    double sim = vertexSimilarity(u, v, vertexOut, vertexIn, tails, heads, config);
                    if (sim > 0) updates[u] = sim;
                }
            }
            
            // Apply updates
            for (const auto &upd : updates)
            {
                int u = upd.first;
                auto it = remainSet.find(make_pair(u, scores[u]));
                if (it != remainSet.end())
                {
                    remainSet.erase(it);
                    scores[u] += upd.second;
                    remainSet.insert(make_pair(u, scores[u]));
                }
            }
        }
        
        // Remove contributions from vertices leaving the window
        if (lastIdx >= config.w)
        {
            int leaving = order[lastIdx - config.w];
            
            // Find affected vertices for leaving
            unordered_set<int> affected;
            auto itOut = vertexOut.find(leaving);
            if (itOut != vertexOut.end()) {
                for (int e : itOut->second) {
                    for (int u : tails[e]) affected.insert(u);
                    for (int x : heads[e]) {
                        auto itX = vertexOut.find(x);
                        if (itX != vertexOut.end()) for (int e1 : itX->second) for (int u : heads[e1]) affected.insert(u);
                    }
                }
            }
            auto itIn = vertexIn.find(leaving);
            if (itIn != vertexIn.end()) {
                for (int e : itIn->second) {
                    for (int u : heads[e]) affected.insert(u);
                    for (int x : tails[e]) {
                        auto itX = vertexIn.find(x);
                        if (itX != vertexIn.end()) for (int e1 : itX->second) for (int u : tails[e1]) affected.insert(u);
                    }
                }
            }
            
            unordered_map<int, double> updates;
            for (int u : affected)
            {
                if (remainSet.find(make_pair(u, scores[u])) != remainSet.end())
                {
                    double sim = vertexSimilarity(u, leaving, vertexOut, vertexIn, tails, heads, config);
                    if (sim > 0) updates[u] = sim;
                }
            }
            
            // Apply updates
            for (const auto &upd : updates)
            {
                int u = upd.first;
                auto it = remainSet.find(make_pair(u, scores[u]));
                if (it != remainSet.end())
                {
                    remainSet.erase(it);
                    scores[u] -= upd.second;
                    if (scores[u] < 1e-9)
                        scores[u] = 0.0;
                    remainSet.insert(make_pair(u, scores[u]));
                }
            }
        }
        
        // Pick best candidate
        auto best = remainSet.begin();
        int nextVertex = best->first;
        remainSet.erase(best);
        order.push_back(nextVertex);
        visited[nextVertex] = true;
        scores.erase(nextVertex);
    }
    
    return order;
}

// Greedy hyperedge reordering with windowed similarity
vector<int> greedyHyperedgeReorder(const vector<vector<int>> &tails,
                                   const vector<vector<int>> &heads,
                                   const DirReorderConfig &config)
{
    vector<int> order;
    vector<bool> visited(tails.size(), false);
    unordered_map<int, double> scores;
    set<pair<int, double>, ReorderCmp> remainSet;
    
    // Build local vertex mappings for fast affected search
    unordered_map<int, vector<int>> localVertexOut;
    unordered_map<int, vector<int>> localVertexIn;
    for (size_t i = 0; i < tails.size(); i++) {
        for (int v : tails[i]) localVertexOut[v].push_back(i);
        for (int v : heads[i]) localVertexIn[v].push_back(i);
    }
    
    // Pick seed hyperedge with largest total size
    int seed = -1;
    int maxSize = -1;
    for (size_t e = 0; e < tails.size(); e++)
    {
        int sz = tails[e].size() + heads[e].size();
        if (sz > maxSize)
        {
            maxSize = sz;
            seed = e;
        }
    }
    
    if (seed == -1)
        return order;
        
    // Add seed to order
    order.push_back(seed);
    visited[seed] = true;
    
    // Initialize scores
    for (size_t e = 0; e < tails.size(); e++)
    {
        if (!visited[e])
        {
            scores[e] = 0.0;
            remainSet.insert(make_pair(e, 0.0));
        }
    }
    
    // Greedy loop
    while (!remainSet.empty())
    {
        int lastIdx = order.size() - 1;
        
        // Update scores based on the most recent hyperedge added
        if (lastIdx >= 0)
        {
            int e = order[lastIdx];
            
            // Find affected hyperedges
            unordered_set<int> affected;
            for (int v : tails[e]) {
                auto it = localVertexOut.find(v);
                if (it != localVertexOut.end()) for (int f : it->second) affected.insert(f);
                auto it2 = localVertexIn.find(v);
                if (it2 != localVertexIn.end()) for (int f : it2->second) affected.insert(f);
            }
            for (int v : heads[e]) {
                auto it = localVertexIn.find(v);
                if (it != localVertexIn.end()) for (int f : it->second) affected.insert(f);
                auto it2 = localVertexOut.find(v);
                if (it2 != localVertexOut.end()) for (int f : it2->second) affected.insert(f);
            }
            
            // Update affected remaining hyperedges with contribution from e
            unordered_map<int, double> updates;
            for (int f : affected)
            {
                if (remainSet.find(make_pair(f, scores[f])) != remainSet.end())
                {
                    double sim = hyperedgeSimilarity(e, f, tails, heads, config);
                    if (sim > 0) updates[f] = sim;
                }
            }
            
            // Apply updates
            for (const auto &upd : updates)
            {
                int f = upd.first;
                auto it = remainSet.find(make_pair(f, scores[f]));
                if (it != remainSet.end())
                {
                    remainSet.erase(it);
                    scores[f] += upd.second;
                    remainSet.insert(make_pair(f, scores[f]));
                }
            }
        }
        
        // Remove contributions from hyperedges leaving the window
        if (lastIdx >= config.w)
        {
            int leaving = order[lastIdx - config.w];
            
            // Find affected hyperedges for leaving
            unordered_set<int> affected;
            for (int v : tails[leaving]) {
                auto it = localVertexOut.find(v);
                if (it != localVertexOut.end()) for (int f : it->second) affected.insert(f);
                auto it2 = localVertexIn.find(v);
                if (it2 != localVertexIn.end()) for (int f : it2->second) affected.insert(f);
            }
            for (int v : heads[leaving]) {
                auto it = localVertexIn.find(v);
                if (it != localVertexIn.end()) for (int f : it->second) affected.insert(f);
                auto it2 = localVertexOut.find(v);
                if (it2 != localVertexOut.end()) for (int f : it2->second) affected.insert(f);
            }
            
            unordered_map<int, double> updates;
            for (int f : affected)
            {
                if (remainSet.find(make_pair(f, scores[f])) != remainSet.end())
                {
                    double sim = hyperedgeSimilarity(leaving, f, tails, heads, config);
                    if (sim > 0) updates[f] = sim;
                }
            }
            
            // Apply updates
            for (const auto &upd : updates)
            {
                int f = upd.first;
                auto it = remainSet.find(make_pair(f, scores[f]));
                if (it != remainSet.end())
                {
                    remainSet.erase(it);
                    scores[f] -= upd.second;
                    if (scores[f] < 1e-9)
                        scores[f] = 0.0;
                    remainSet.insert(make_pair(f, scores[f]));
                }
            }
        }
        
        // Pick best candidate
        auto best = remainSet.begin();
        int nextEdge = best->first;
        remainSet.erase(best);
        order.push_back(nextEdge);
        visited[nextEdge] = true;
        scores.erase(nextEdge);
    }
    
    return order;
}

// Alternating optimization: reorder vertices, then hyperedges, repeat
pair<vector<int>, vector<int>> alternatingReorder(vector<vector<int>> &tails,
                                                   vector<vector<int>> &heads,
                                                   unordered_map<int, vector<int>> &vertexOut,
                                                   unordered_map<int, vector<int>> &vertexIn,
                                                   const DirReorderConfig &config,
                                                   int iterations = 3)
{
    vector<int> vertexOrder;
    vector<int> edgeOrder;
    
    for (int iter = 0; iter < iterations; iter++)
    {
        cout << "Alternating iteration " << (iter + 1) << "/" << iterations << endl;
        
        // Reorder vertices
        vertexOrder = greedyVertexReorder(tails, heads, vertexOut, vertexIn, config);
        
        // Build vertex ID mapping
        unordered_map<int, int> oldToNew;
        for (size_t i = 0; i < vertexOrder.size(); i++)
            oldToNew[vertexOrder[i]] = i;
            
        // Remap tails and heads to new vertex IDs and sort for fast intersection
        for (auto &tail : tails)
        {
            for (auto &v : tail)
            {
                if (oldToNew.find(v) != oldToNew.end())
                    v = oldToNew[v];
            }
            sort(tail.begin(), tail.end());
        }
        for (auto &head : heads)
        {
            for (auto &v : head)
            {
                if (oldToNew.find(v) != oldToNew.end())
                    v = oldToNew[v];
            }
            sort(head.begin(), head.end());
        }
        
        // Rebuild vertex incident lists with new IDs
        vertexOut.clear();
        vertexIn.clear();
        for (size_t e = 0; e < tails.size(); e++)
        {
            for (int v : tails[e])
                vertexOut[v].push_back(e);
            for (int v : heads[e])
                vertexIn[v].push_back(e);
        }
        
        // Reorder hyperedges
        edgeOrder = greedyHyperedgeReorder(tails, heads, config);
        
        // Reorder the tail/head arrays according to edgeOrder
        vector<vector<int>> newTails(tails.size());
        vector<vector<int>> newHeads(heads.size());
        for (size_t i = 0; i < edgeOrder.size(); i++)
        {
            newTails[i] = tails[edgeOrder[i]];
            newHeads[i] = heads[edgeOrder[i]];
        }
        tails = newTails;
        heads = newHeads;
        
        // Rebuild vertex incident lists with new edge IDs
        vertexOut.clear();
        vertexIn.clear();
        for (size_t e = 0; e < tails.size(); e++)
        {
            for (int v : tails[e])
                vertexOut[v].push_back(e);
            for (int v : heads[e])
                vertexIn[v].push_back(e);
        }
    }
    
    // Final vertex ordering uses sequential IDs after remapping
    unordered_set<int> allVerts;
    for (const auto &p : vertexOut) allVerts.insert(p.first);
    for (const auto &p : vertexIn)  allVerts.insert(p.first);
    vertexOrder.assign(allVerts.begin(), allVerts.end());
    sort(vertexOrder.begin(), vertexOrder.end());
    
    // Final edge ordering
    edgeOrder.clear();
    for (size_t i = 0; i < tails.size(); i++)
        edgeOrder.push_back(i);
        
    return make_pair(vertexOrder, edgeOrder);
}

#endif

