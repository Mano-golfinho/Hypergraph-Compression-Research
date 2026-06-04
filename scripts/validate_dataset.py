#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Directed Hypergraph Dataset Validator and Statistics Tool

This script checks if a dataset meets the requirements for directed hypergraph processing
and displays comprehensive statistics about the dataset.

Supports two formats:
1. Raw format: Single file with "T: ... H: ..." lines
2. Processed format: Multiple files (-vertexSet, -vOutSet, -vInSet, -tailSet, -headSet)

Usage:
    python validate_dataset.py <dataset_path> <dataset_name>
    
Examples:
    # Check raw format
    python validate_dataset.py data/ test_small
    
    # Check processed format
    python validate_dataset.py result/baseline/ test_small
"""

import os
import sys
from pathlib import Path
from collections import defaultdict, Counter
import statistics

# Fix Windows console encoding issues
if sys.platform == 'win32':
    import io
    sys.stdout = io.TextIOWrapper(sys.stdout.buffer, encoding='utf-8', errors='replace')
    sys.stderr = io.TextIOWrapper(sys.stderr.buffer, encoding='utf-8', errors='replace')


class DatasetValidator:
    """Validates and analyzes directed hypergraph datasets"""
    
    PROCESSED_SUFFIXES = [
        '-vertexSet',
        '-vOutSet', 
        '-vInSet',
        '-tailSet',
        '-headSet'
    ]
    
    def __init__(self, data_dir, dataset_name):
        self.data_dir = Path(data_dir)
        self.dataset_name = dataset_name
        self.files = {}
        self.stats = {}
        self.errors = []
        self.warnings = []
        self.format_type = None  # 'raw' or 'processed'
        
    def validate(self):
        """Run full validation and collect statistics"""
        print(f"\n{'='*70}")
        print(f"  Directed Hypergraph Dataset Validation")
        print(f"{'='*70}")
        print(f"Dataset: {self.dataset_name}")
        print(f"Location: {self.data_dir}")
        print(f"{'='*70}\n")
        
        # Step 1: Detect format
        if not self._detect_format():
            return False
            
        # Step 2: Load and validate data
        if not self._load_data():
            return False
            
        # Step 3: Validate data integrity
        if not self._validate_integrity():
            return False
            
        # Step 4: Compute statistics
        self._compute_statistics()
        
        # Step 5: Display results
        self._display_results()
        
        return len(self.errors) == 0
    
    def _detect_format(self):
        """Detect whether dataset is in raw or processed format"""
        print("Step 1: Detecting format...")
        print("-" * 70)
        
        # Check for raw format (single file)
        raw_file = self.data_dir / self.dataset_name
        if raw_file.exists() and raw_file.is_file():
            self.format_type = 'raw'
            self.files['raw'] = raw_file
            size = raw_file.stat().st_size
            print(f"  Format: RAW (single file)")
            print(f"  File: {raw_file.name} ({size:,} bytes)")
            print()
            return True
        
        # Check for processed format (multiple files)
        all_exist = True
        for suffix in self.PROCESSED_SUFFIXES:
            filename = self.dataset_name + suffix
            filepath = self.data_dir / filename
            if filepath.exists():
                self.files[suffix] = filepath
            else:
                all_exist = False
                break
        
        if all_exist:
            self.format_type = 'processed'
            print(f"  Format: PROCESSED (multiple files)")
            for suffix in self.PROCESSED_SUFFIXES:
                filepath = self.files[suffix]
                size = filepath.stat().st_size
                print(f"    {filepath.name:30s} ({size:,} bytes)")
            print()
            return True
        
        # Neither format found
        self.errors.append(f"Dataset '{self.dataset_name}' not found in either format")
        print(f"  �?Neither raw file nor processed files found for '{self.dataset_name}'")
        print(f"\n  Expected:")
        print(f"    RAW: {raw_file}")
        print(f"    OR PROCESSED: {self.dataset_name}-vertexSet, etc.")
        print()
        return False
    
    def _load_data(self):
        """Load data from files"""
        print("Step 2: Loading data...")
        print("-" * 70)
        
        try:
            if self.format_type == 'raw':
                return self._load_raw_format()
            else:
                return self._load_processed_format()
        except Exception as e:
            self.errors.append(f"Error loading data: {str(e)}")
            print(f"  �?Error: {str(e)}\n")
            return False
    
    def _load_raw_format(self):
        """Load data from raw format file"""
        self.hyperedges = []
        all_vertices = set()
        
        with open(self.files['raw'], 'r') as f:
            for line_num, line in enumerate(f, 1):
                line = line.strip()
                if not line:
                    continue
                
                # Parse "T: ... H: ..." format
                if 'T:' not in line or 'H:' not in line:
                    self.warnings.append(f"Line {line_num}: Invalid format (missing T: or H:)")
                    continue
                
                try:
                    parts = line.split('H:')
                    tail_part = parts[0].replace('T:', '').strip()
                    head_part = parts[1].strip()
                    
                    tail_vertices = [int(x) for x in tail_part.split()] if tail_part else []
                    head_vertices = [int(x) for x in head_part.split()] if head_part else []
                    
                    all_vertices.update(tail_vertices)
                    all_vertices.update(head_vertices)
                    
                    self.hyperedges.append({
                        'tail': tail_vertices,
                        'head': head_vertices,
                        'all': tail_vertices + head_vertices
                    })
                except Exception as e:
                    self.warnings.append(f"Line {line_num}: Parse error - {str(e)}")
        
        self.num_hyperedges = len(self.hyperedges)
        self.num_vertices = max(all_vertices) + 1 if all_vertices else 0
        
        print(f"  �?Loaded {self.num_hyperedges} hyperedges")
        print(f"  �?Detected {self.num_vertices} vertices (0-indexed)")
        print()
        return True
    
    def _load_processed_format(self):
        """Load data from processed format files"""
        # Load vertex set (hyperedge definitions)
        with open(self.files['-vertexSet'], 'r') as f:
            self.vertex_set = [list(map(int, line.strip().split())) for line in f if line.strip()]
        print(f"  �?Loaded {len(self.vertex_set)} hyperedges from vertexSet")
        
        # Load vOutSet (out-degrees for vertices)
        with open(self.files['-vOutSet'], 'r') as f:
            self.v_out_set = [list(map(int, line.strip().split())) for line in f if line.strip()]
        print(f"  �?Loaded {len(self.v_out_set)} entries from vOutSet")
        
        # Load vInSet (in-degrees for vertices)
        with open(self.files['-vInSet'], 'r') as f:
            self.v_in_set = [list(map(int, line.strip().split())) for line in f if line.strip()]
        print(f"  �?Loaded {len(self.v_in_set)} entries from vInSet")
        
        # Load tailSet (tail vertices of hyperedges)
        with open(self.files['-tailSet'], 'r') as f:
            self.tail_set = [list(map(int, line.strip().split())) for line in f if line.strip()]
        print(f"  �?Loaded {len(self.tail_set)} entries from tailSet")
        
        # Load headSet (head vertices of hyperedges)
        with open(self.files['-headSet'], 'r') as f:
            self.head_set = [list(map(int, line.strip().split())) for line in f if line.strip()]
        print(f"  �?Loaded {len(self.head_set)} entries from headSet")
        
        print()
        return True
    
    def _validate_integrity(self):
        """Validate data integrity and consistency"""
        print("Step 3: Validating data integrity...")
        print("-" * 70)
        
        if self.format_type == 'raw':
            return self._validate_raw_integrity()
        else:
            return self._validate_processed_integrity()
    
    def _validate_raw_integrity(self):
        """Validate raw format integrity"""
        valid = True
        
        # Check if we have hyperedges
        if not self.hyperedges:
            self.errors.append("No hyperedges found")
            print("  �?No hyperedges found")
            valid = False
        else:
            print(f"  �?Found {self.num_hyperedges} hyperedges")
        
        if self.num_vertices == 0:
            self.errors.append("No vertices found")
            print("  �?No vertices found")
            valid = False
        else:
            print(f"  �?Found {self.num_vertices} vertices")
        
        # Check for empty hyperedges
        empty_count = sum(1 for he in self.hyperedges if not he['all'])
        if empty_count > 0:
            self.warnings.append(f"Found {empty_count} empty hyperedges")
            print(f"  �?Found {empty_count} empty hyperedges")
        else:
            print(f"  �?No empty hyperedges")
        
        # Check for hyperedges with only tail or only head
        only_tail = sum(1 for he in self.hyperedges if he['tail'] and not he['head'])
        only_head = sum(1 for he in self.hyperedges if he['head'] and not he['tail'])
        
        if only_tail > 0:
            self.warnings.append(f"Found {only_tail} hyperedges with only tail vertices")
            print(f"  �?{only_tail} hyperedges have only tail vertices")
        
        if only_head > 0:
            self.warnings.append(f"Found {only_head} hyperedges with only head vertices")
            print(f"  �?{only_head} hyperedges have only head vertices")
        
        if only_tail == 0 and only_head == 0:
            print(f"  �?All hyperedges have both tail and head vertices")
        
        print()
        return valid
    
    def _validate_processed_integrity(self):
        """Validate processed format integrity"""
        valid = True
        
        # Check if vertexSet is non-empty
        if not self.vertex_set:
            self.errors.append("vertexSet is empty")
            print("  �?vertexSet is empty")
            valid = False
        else:
            print(f"  �?vertexSet contains {len(self.vertex_set)} hyperedges")
        
        # Extract number of vertices and hyperedges from data
        all_vertices = set()
        for hyperedge in self.vertex_set:
            all_vertices.update(hyperedge)
        
        if all_vertices:
            self.num_vertices = max(all_vertices) + 1  # Assuming 0-indexed
            print(f"  �?Detected {self.num_vertices} unique vertices (0-indexed)")
        else:
            self.errors.append("No vertices found in vertexSet")
            print("  �?No vertices found in vertexSet")
            valid = False
        
        self.num_hyperedges = len(self.vertex_set)
        
        # Check vOutSet and vInSet dimensions
        expected_vertices = self.num_vertices
        if len(self.v_out_set) != expected_vertices:
            self.warnings.append(f"vOutSet has {len(self.v_out_set)} entries, expected {expected_vertices}")
            print(f"  �?vOutSet dimension mismatch: {len(self.v_out_set)} vs {expected_vertices}")
        else:
            print(f"  �?vOutSet dimension matches vertex count")
        
        if len(self.v_in_set) != expected_vertices:
            self.warnings.append(f"vInSet has {len(self.v_in_set)} entries, expected {expected_vertices}")
            print(f"  �?vInSet dimension mismatch: {len(self.v_in_set)} vs {expected_vertices}")
        else:
            print(f"  �?vInSet dimension matches vertex count")
        
        # Check tailSet and headSet dimensions
        if len(self.tail_set) != self.num_hyperedges:
            self.warnings.append(f"tailSet has {len(self.tail_set)} entries, expected {self.num_hyperedges}")
            print(f"  �?tailSet dimension mismatch: {len(self.tail_set)} vs {self.num_hyperedges}")
        else:
            print(f"  �?tailSet dimension matches hyperedge count")
        
        if len(self.head_set) != self.num_hyperedges:
            self.warnings.append(f"headSet has {len(self.head_set)} entries, expected {self.num_hyperedges}")
            print(f"  �?headSet dimension mismatch: {len(self.head_set)} vs {self.num_hyperedges}")
        else:
            print(f"  �?headSet dimension matches hyperedge count")
        
        # Check for empty hyperedges
        empty_hyperedges = sum(1 for he in self.vertex_set if not he)
        if empty_hyperedges > 0:
            self.warnings.append(f"Found {empty_hyperedges} empty hyperedges")
            print(f"  �?Found {empty_hyperedges} empty hyperedges")
        else:
            print(f"  �?No empty hyperedges found")
        
        print()
        return valid
    
    def _compute_statistics(self):
        """Compute comprehensive statistics"""
        print("Step 4: Computing statistics...")
        print("-" * 70)
        
        if self.format_type == 'raw':
            self._compute_raw_statistics()
        else:
            self._compute_processed_statistics()
        
        # File sizes
        total_size = sum(f.stat().st_size for f in self.files.values())
        self.stats['total_file_size'] = total_size
        
        print(f"  �?Computed {len(self.stats)} statistics\n")
    
    def _compute_raw_statistics(self):
        """Compute statistics for raw format"""
        self.stats['num_vertices'] = self.num_vertices
        self.stats['num_hyperedges'] = self.num_hyperedges
        
        # Hyperedge size statistics
        hyperedge_sizes = [len(he['all']) for he in self.hyperedges if he['all']]
        if hyperedge_sizes:
            self.stats['min_hyperedge_size'] = min(hyperedge_sizes)
            self.stats['max_hyperedge_size'] = max(hyperedge_sizes)
            self.stats['avg_hyperedge_size'] = statistics.mean(hyperedge_sizes)
            self.stats['median_hyperedge_size'] = statistics.median(hyperedge_sizes)
        
        # Tail and head statistics
        tail_sizes = [len(he['tail']) for he in self.hyperedges if he['tail']]
        head_sizes = [len(he['head']) for he in self.hyperedges if he['head']]
        
        if tail_sizes:
            self.stats['min_tail_size'] = min(tail_sizes)
            self.stats['max_tail_size'] = max(tail_sizes)
            self.stats['avg_tail_size'] = statistics.mean(tail_sizes)
        
        if head_sizes:
            self.stats['min_head_size'] = min(head_sizes)
            self.stats['max_head_size'] = max(head_sizes)
            self.stats['avg_head_size'] = statistics.mean(head_sizes)
        
        # Compute vertex degrees
        out_degree = defaultdict(int)
        in_degree = defaultdict(int)
        
        for he in self.hyperedges:
            # Each tail vertex connects to all head vertices
            for t in he['tail']:
                out_degree[t] += len(he['head'])
            for h in he['head']:
                in_degree[h] += len(he['tail'])
        
        out_degrees = list(out_degree.values())
        in_degrees = list(in_degree.values())
        
        if out_degrees:
            self.stats['min_out_degree'] = min(out_degrees)
            self.stats['max_out_degree'] = max(out_degrees)
            self.stats['avg_out_degree'] = statistics.mean(out_degrees)
            self.stats['median_out_degree'] = statistics.median(out_degrees)
            self.stats['isolated_vertices_out'] = self.num_vertices - len(out_degree)
        
        if in_degrees:
            self.stats['min_in_degree'] = min(in_degrees)
            self.stats['max_in_degree'] = max(in_degrees)
            self.stats['avg_in_degree'] = statistics.mean(in_degrees)
            self.stats['median_in_degree'] = statistics.median(in_degrees)
            self.stats['isolated_vertices_in'] = self.num_vertices - len(in_degree)
        
        # Density
        total_incidences = sum(len(he['all']) for he in self.hyperedges)
        max_incidences = self.num_vertices * self.num_hyperedges
        self.stats['density'] = total_incidences / max_incidences if max_incidences > 0 else 0
        self.stats['total_incidences'] = total_incidences
    
    def _compute_processed_statistics(self):
        """Compute statistics for processed format"""
        self.stats['num_vertices'] = self.num_vertices
        self.stats['num_hyperedges'] = self.num_hyperedges
        
        # Hyperedge size statistics
        hyperedge_sizes = [len(he) for he in self.vertex_set if he]
        if hyperedge_sizes:
            self.stats['min_hyperedge_size'] = min(hyperedge_sizes)
            self.stats['max_hyperedge_size'] = max(hyperedge_sizes)
            self.stats['avg_hyperedge_size'] = statistics.mean(hyperedge_sizes)
            self.stats['median_hyperedge_size'] = statistics.median(hyperedge_sizes)
        
        # Vertex degree statistics (out-degree)
        out_degrees = [len(neighbors) for neighbors in self.v_out_set if neighbors]
        if out_degrees:
            self.stats['min_out_degree'] = min(out_degrees)
            self.stats['max_out_degree'] = max(out_degrees)
            self.stats['avg_out_degree'] = statistics.mean(out_degrees)
            self.stats['median_out_degree'] = statistics.median(out_degrees)
            self.stats['isolated_vertices_out'] = sum(1 for d in self.v_out_set if not d)
        
        # Vertex degree statistics (in-degree)
        in_degrees = [len(neighbors) for neighbors in self.v_in_set if neighbors]
        if in_degrees:
            self.stats['min_in_degree'] = min(in_degrees)
            self.stats['max_in_degree'] = max(in_degrees)
            self.stats['avg_in_degree'] = statistics.mean(in_degrees)
            self.stats['median_in_degree'] = statistics.median(in_degrees)
            self.stats['isolated_vertices_in'] = sum(1 for d in self.v_in_set if not d)
        
        # Tail and head set statistics
        tail_sizes = [len(tails) for tails in self.tail_set if tails]
        head_sizes = [len(heads) for heads in self.head_set if heads]
        
        if tail_sizes:
            self.stats['min_tail_size'] = min(tail_sizes)
            self.stats['max_tail_size'] = max(tail_sizes)
            self.stats['avg_tail_size'] = statistics.mean(tail_sizes)
        
        if head_sizes:
            self.stats['min_head_size'] = min(head_sizes)
            self.stats['max_head_size'] = max(head_sizes)
            self.stats['avg_head_size'] = statistics.mean(head_sizes)
        
        # Density
        total_incidences = sum(len(he) for he in self.vertex_set)
        max_incidences = self.num_vertices * self.num_hyperedges
        self.stats['density'] = total_incidences / max_incidences if max_incidences > 0 else 0
        self.stats['total_incidences'] = total_incidences
    
    def _display_results(self):
        """Display validation results and statistics"""
        print("="*70)
        print("  VALIDATION RESULTS")
        print("="*70)
        
        if self.errors:
            print(f"\n�?VALIDATION FAILED - {len(self.errors)} error(s) found:")
            for i, error in enumerate(self.errors, 1):
                print(f"  {i}. {error}")
        else:
            print("\n�?VALIDATION PASSED - Dataset is valid!")
        
        if self.warnings:
            print(f"\n�? {len(self.warnings)} warning(s):")
            for i, warning in enumerate(self.warnings, 1):
                print(f"  {i}. {warning}")
        
        print(f"\n{'='*70}")
        print("  DATASET STATISTICS")
        print(f"{'='*70}\n")
        
        print(f"Format Type:        {self.format_type.upper()}")
        print(f"\nBasic Counts:")
        print(f"  Vertices:           {self.stats['num_vertices']:,}")
        print(f"  Hyperedges:         {self.stats['num_hyperedges']:,}")
        print(f"  Total Incidences:   {self.stats['total_incidences']:,}")
        print(f"  Density:            {self.stats['density']:.6f}")
        
        print("\nHyperedge Size Statistics:")
        print(f"  Min:                {self.stats['min_hyperedge_size']}")
        print(f"  Max:                {self.stats['max_hyperedge_size']}")
        print(f"  Average:            {self.stats['avg_hyperedge_size']:.2f}")
        print(f"  Median:             {self.stats['median_hyperedge_size']:.1f}")
        
        print("\nVertex Out-Degree Statistics:")
        print(f"  Min:                {self.stats['min_out_degree']}")
        print(f"  Max:                {self.stats['max_out_degree']}")
        print(f"  Average:            {self.stats['avg_out_degree']:.2f}")
        print(f"  Median:             {self.stats['median_out_degree']:.1f}")
        print(f"  Isolated (out=0):   {self.stats['isolated_vertices_out']}")
        
        print("\nVertex In-Degree Statistics:")
        print(f"  Min:                {self.stats['min_in_degree']}")
        print(f"  Max:                {self.stats['max_in_degree']}")
        print(f"  Average:            {self.stats['avg_in_degree']:.2f}")
        print(f"  Median:             {self.stats['median_in_degree']:.1f}")
        print(f"  Isolated (in=0):    {self.stats['isolated_vertices_in']}")
        
        print("\nDirected Structure:")
        print(f"  Min Tail Size:      {self.stats['min_tail_size']}")
        print(f"  Max Tail Size:      {self.stats['max_tail_size']}")
        print(f"  Avg Tail Size:      {self.stats['avg_tail_size']:.2f}")
        print(f"  Min Head Size:      {self.stats['min_head_size']}")
        print(f"  Max Head Size:      {self.stats['max_head_size']}")
        print(f"  Avg Head Size:      {self.stats['avg_head_size']:.2f}")
        
        print("\nStorage Information:")
        print(f"  Total File Size:    {self.stats['total_file_size']:,} bytes ({self.stats['total_file_size']/1024:.2f} KB)")
        
        print(f"\n{'='*70}\n")


def main():
    if len(sys.argv) < 3:
        print("Usage: python validate_dataset.py <dataset_path> <dataset_name>")
        print("\nExamples:")
        print("  python validate_dataset.py data/ test_small")
        print("  python validate_dataset.py result/baseline/ test_5k_random")
        sys.exit(1)
    
    data_dir = sys.argv[1]
    dataset_name = sys.argv[2]
    
    validator = DatasetValidator(data_dir, dataset_name)
    success = validator.validate()
    
    sys.exit(0 if success else 1)


if __name__ == "__main__":
    main()
