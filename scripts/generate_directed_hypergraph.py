#!/usr/bin/env python3
"""
Random Directed Hypergraph Generator
Generates synthetic directed hypergraphs for testing the compression pipeline.
"""

import random
import argparse
import os
from pathlib import Path


def generate_directed_hypergraph(
    num_vertices,
    num_hyperedges,
    min_tail_size=1,
    max_tail_size=5,
    min_head_size=1,
    max_head_size=5,
    seed=42
):
    """
    Generate a random directed hypergraph.
    
    Args:
        num_vertices: Number of vertices in the graph
        num_hyperedges: Number of hyperedges to generate
        min_tail_size: Minimum number of vertices in tail
        max_tail_size: Maximum number of vertices in tail
        min_head_size: Minimum number of vertices in head
        max_head_size: Maximum number of vertices in head
        seed: Random seed for reproducibility
    
    Returns:
        List of (tail_vertices, head_vertices) tuples
    """
    random.seed(seed)
    hyperedges = []
    
    for _ in range(num_hyperedges):
        # Random sizes for tail and head
        tail_size = random.randint(min_tail_size, max_tail_size)
        head_size = random.randint(min_head_size, max_head_size)
        
        # Sample random vertices (without replacement within each set)
        tail = random.sample(range(num_vertices), min(tail_size, num_vertices))
        head = random.sample(range(num_vertices), min(head_size, num_vertices))
        
        # Ensure tail and head are non-empty
        if tail and head:
            hyperedges.append((sorted(tail), sorted(head)))
    
    return hyperedges


def generate_with_structure(
    num_vertices,
    num_hyperedges,
    structure_type='random',
    density=0.3,
    seed=42
):
    """
    Generate directed hypergraph with specific structural properties.
    
    Args:
        num_vertices: Number of vertices
        num_hyperedges: Number of hyperedges
        structure_type: 'random', 'clustered', 'chain', 'bipartite'
        density: Edge density (0-1)
        seed: Random seed
    """
    random.seed(seed)
    hyperedges = []
    
    if structure_type == 'random':
        return generate_directed_hypergraph(
            num_vertices, num_hyperedges,
            min_tail_size=1, max_tail_size=max(3, num_vertices//10),
            min_head_size=1, max_head_size=max(3, num_vertices//10),
            seed=seed
        )
    
    elif structure_type == 'clustered':
        # Create clusters with dense internal connections
        num_clusters = max(2, num_vertices // 20)
        cluster_size = num_vertices // num_clusters
        
        for _ in range(num_hyperedges):
            # Pick a cluster
            cluster_id = random.randint(0, num_clusters - 1)
            cluster_start = cluster_id * cluster_size
            cluster_end = min((cluster_id + 1) * cluster_size, num_vertices)
            
            # Sample from cluster with some probability of cross-cluster edges
            if random.random() < 0.8:  # 80% intra-cluster
                tail_vertices = range(cluster_start, cluster_end)
                head_vertices = range(cluster_start, cluster_end)
            else:  # 20% cross-cluster
                tail_cluster = random.randint(0, num_clusters - 1)
                head_cluster = random.randint(0, num_clusters - 1)
                tail_vertices = range(tail_cluster * cluster_size, 
                                     min((tail_cluster + 1) * cluster_size, num_vertices))
                head_vertices = range(head_cluster * cluster_size,
                                     min((head_cluster + 1) * cluster_size, num_vertices))
            
            tail_size = random.randint(1, 3)
            head_size = random.randint(1, 3)
            tail = random.sample(list(tail_vertices), min(tail_size, len(list(tail_vertices))))
            head = random.sample(list(head_vertices), min(head_size, len(list(head_vertices))))
            
            if tail and head:
                hyperedges.append((sorted(tail), sorted(head)))
    
    elif structure_type == 'chain':
        # Create chain-like structure (good for 2-hop patterns)
        for i in range(num_hyperedges):
            # Create overlapping chains
            tail_start = (i * 2) % (num_vertices - 5)
            head_start = (i * 2 + 2) % (num_vertices - 5)
            
            tail = list(range(tail_start, tail_start + 2))
            head = list(range(head_start, head_start + 2))
            
            hyperedges.append((tail, head))
    
    elif structure_type == 'bipartite':
        # Create bipartite-like structure
        partition_point = num_vertices // 2
        
        for _ in range(num_hyperedges):
            # Tail from first partition, head from second
            if random.random() < 0.9:
                tail = random.sample(range(partition_point), 
                                    random.randint(1, min(3, partition_point)))
                head = random.sample(range(partition_point, num_vertices),
                                    random.randint(1, min(3, num_vertices - partition_point)))
            else:
                # Some reverse edges
                tail = random.sample(range(partition_point, num_vertices),
                                    random.randint(1, min(3, num_vertices - partition_point)))
                head = random.sample(range(partition_point),
                                    random.randint(1, min(3, partition_point)))
            
            if tail and head:
                hyperedges.append((sorted(tail), sorted(head)))
    
    return hyperedges


def write_hypergraph(hyperedges, output_file):
    """Write hypergraph to file in T:/H: format."""
    with open(output_file, 'w') as f:
        for tail, head in hyperedges:
            tail_str = ' '.join(map(str, tail))
            head_str = ' '.join(map(str, head))
            f.write(f"T: {tail_str} H: {head_str}\n")


def generate_statistics(hyperedges, num_vertices):
    """Print statistics about the generated hypergraph."""
    if not hyperedges:
        print("No hyperedges generated!")
        return
    
    tail_sizes = [len(tail) for tail, _ in hyperedges]
    head_sizes = [len(head) for _, head in hyperedges]
    
    # Compute vertex degrees
    out_degree = [0] * num_vertices
    in_degree = [0] * num_vertices
    
    for tail, head in hyperedges:
        for v in tail:
            out_degree[v] += 1
        for v in head:
            in_degree[v] += 1
    
    print(f"\n=== Hypergraph Statistics ===")
    print(f"Vertices: {num_vertices}")
    print(f"Hyperedges: {len(hyperedges)}")
    print(f"\nTail sizes:")
    print(f"  Min: {min(tail_sizes)}, Max: {max(tail_sizes)}, Avg: {sum(tail_sizes)/len(tail_sizes):.2f}")
    print(f"Head sizes:")
    print(f"  Min: {min(head_sizes)}, Max: {max(head_sizes)}, Avg: {sum(head_sizes)/len(head_sizes):.2f}")
    print(f"\nVertex degrees:")
    print(f"  Out - Min: {min(out_degree)}, Max: {max(out_degree)}, Avg: {sum(out_degree)/num_vertices:.2f}")
    print(f"  In  - Min: {min(in_degree)}, Max: {max(in_degree)}, Avg: {sum(in_degree)/num_vertices:.2f}")
    
    # Isolated vertices
    isolated = sum(1 for i in range(num_vertices) if out_degree[i] == 0 and in_degree[i] == 0)
    print(f"  Isolated vertices: {isolated}")


def main():
    parser = argparse.ArgumentParser(
        description='Generate random directed hypergraphs for testing'
    )
    parser.add_argument('-v', '--vertices', type=int, default=100,
                       help='Number of vertices (default: 100)')
    parser.add_argument('-e', '--edges', type=int, default=200,
                       help='Number of hyperedges (default: 200)')
    parser.add_argument('-s', '--structure', type=str, default='random',
                       choices=['random', 'clustered', 'chain', 'bipartite'],
                       help='Graph structure type (default: random)')
    parser.add_argument('-o', '--output', type=str, required=True,
                       help='Output file path')
    parser.add_argument('--seed', type=int, default=42,
                       help='Random seed (default: 42)')
    parser.add_argument('--min-tail', type=int, default=1,
                       help='Minimum tail size (default: 1)')
    parser.add_argument('--max-tail', type=int, default=5,
                       help='Maximum tail size (default: 5)')
    parser.add_argument('--min-head', type=int, default=1,
                       help='Minimum head size (default: 1)')
    parser.add_argument('--max-head', type=int, default=5,
                       help='Maximum head size (default: 5)')
    
    args = parser.parse_args()
    
    # Create output directory if needed
    output_path = Path(args.output)
    output_path.parent.mkdir(parents=True, exist_ok=True)
    
    print(f"Generating directed hypergraph...")
    print(f"  Vertices: {args.vertices}")
    print(f"  Hyperedges: {args.edges}")
    print(f"  Structure: {args.structure}")
    print(f"  Seed: {args.seed}")
    
    if args.structure == 'random':
        hyperedges = generate_directed_hypergraph(
            args.vertices, args.edges,
            args.min_tail, args.max_tail,
            args.min_head, args.max_head,
            args.seed
        )
    else:
        hyperedges = generate_with_structure(
            args.vertices, args.edges,
            args.structure,
            seed=args.seed
        )
    
    # Write to file
    write_hypergraph(hyperedges, args.output)
    print(f"\nWrote hypergraph to: {args.output}")
    
    # Print statistics
    generate_statistics(hyperedges, args.vertices)


if __name__ == '__main__':
    main()

