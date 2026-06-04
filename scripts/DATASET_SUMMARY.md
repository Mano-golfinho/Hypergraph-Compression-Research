# Dataset Summary

This document provides a quick reference for all available datasets in this project, including their key statistics and characteristics.

## Available Datasets

All datasets are located in `data/` directory.

### 1. test_small
**Purpose**: Quick validation and debugging

| Metric | Value |
|--------|-------|
| Vertices | 8 |
| Hyperedges | 10 |
| Total Incidences | 42 |
| Density | 0.525000 |
| Avg Hyperedge Size | 4.20 |
| Avg Out-Degree | 6.29 |
| Avg In-Degree | 5.50 |
| Avg Tail Size | 2.00 |
| Avg Head Size | 2.20 |
| File Size | 156 bytes (0.15 KB) |

**Characteristics**: Very small, high density, suitable for quick testing and debugging.

---

### 2. test_5k_random
**Purpose**: Performance testing with random structure

| Metric | Value |
|--------|-------|
| Vertices | 500 |
| Hyperedges | 5,000 |
| Total Incidences | 29,979 |
| Density | 0.011992 |
| Avg Hyperedge Size | 6.00 |
| Avg Out-Degree | 89.72 |
| Avg In-Degree | 89.72 |
| Avg Tail Size | 3.04 |
| Avg Head Size | 2.96 |
| File Size | 148,167 bytes (144.69 KB) |

**Characteristics**: Medium size, random structure, uniform degree distribution.

---

### 3. test_5k_clustered
**Purpose**: Performance testing with clustered structure

| Metric | Value |
|--------|-------|
| Vertices | 500 |
| Hyperedges | 5,000 |
| Total Incidences | ~30,000 |
| Density | ~0.012 |
| File Size | 110,515 bytes (107.93 KB) |

**Characteristics**: Same size as test_5k_random but with clustered structure. Better cache locality expected.

---

### 4. test_70k_random
**Purpose**: Large-scale performance testing with random structure

| Metric | Value |
|--------|-------|
| Vertices | 3,000 |
| Hyperedges | 70,000 |
| Total Incidences | 420,304 |
| Density | 0.002001 |
| Avg Hyperedge Size | 6.00 |
| Avg Out-Degree | 210.50 |
| Avg In-Degree | 210.50 |
| Avg Tail Size | 3.00 |
| Avg Head Size | 3.00 |
| File Size | 2,436,162 bytes (2.38 MB) |

**Characteristics**: Large scale, random structure, suitable for stress testing and benchmarking.

---

### 5. test_70k_clustered
**Purpose**: Large-scale performance testing with clustered structure

| Metric | Value |
|--------|-------|
| Vertices | 3,000 |
| Hyperedges | 70,000 |
| Total Incidences | ~420,000 |
| Density | ~0.002 |
| File Size | 1,784,131 bytes (1.70 MB) |

**Characteristics**: Same size as test_70k_random but with clustered structure. Best for testing cache optimization effects.

---

### 6. test_270k_random
**Purpose**: Very large-scale stress testing

| Metric | Value |
|--------|-------|
| File Size | 6,920,753 bytes (6.76 MB) |

**Characteristics**: Very large dataset, suitable for stress testing and scalability analysis.

---

### 7. test_270k_clustered
**Purpose**: Very large-scale stress testing with locality

| Metric | Value |
|--------|-------|
| File Size | 9,434,668 bytes (9.21 MB) |

**Characteristics**: Very large clustered dataset, best for testing extreme cache optimization scenarios.

---

## Dataset Selection Guide

### For Development and Debugging
Use **test_small** - fast iteration, easy to inspect manually.

### For Quick Performance Testing
Use **test_5k_random** or **test_5k_clustered** - reasonable size, completes in seconds.

### For Comprehensive Benchmarking
Use **test_70k_random** and **test_70k_clustered** - good balance of size and runtime.

### For Stress Testing
Use **test_270k_random** and **test_270k_clustered** - maximum scale available.

---

## Comparing Random vs Clustered

**Random Datasets:**
- Uniform vertex distribution
- Less cache locality
- Tests worst-case performance
- Good for general-purpose algorithms

**Clustered Datasets:**
- Vertices form communities
- Better cache locality
- Tests best-case performance with reordering
- Demonstrates optimization effectiveness

**Key Insight**: The performance gap between baseline and reordered versions is typically larger on clustered datasets, demonstrating the effectiveness of cache-aware reordering.

---

## Validating Datasets

To validate any dataset and see its statistics:

```bash
# Linux/WSL
./validate_dataset.sh ../data/ <dataset_name>

# Windows PowerShell
.\validate_dataset.ps1 ..\data\ <dataset_name>

# Or directly with Python
python validate_dataset.py ../data/ <dataset_name>
```

See [README_VALIDATION.md](README_VALIDATION.md) for detailed documentation.

---

## Adding Custom Datasets

1. **Format**: Follow the `T: ... H: ...` format
2. **Location**: Place in `data/`
3. **Validate**: Run validation tool before use
4. **Update**: Modify `run_complete_comparison.sh` DATASETS variable to include your dataset

See [../USER_GUIDE.md](../USER_GUIDE.md) for complete instructions.


