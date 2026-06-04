# Dataset Validation Tool

## Overview

The dataset validation tool checks if directed hypergraph datasets are properly formatted and displays comprehensive statistics about them. It supports both **raw input format** and **processed storage format**.

## Supported Formats

### 1. Raw Format (Input Data)
Single file with hyperedges in the format:
```
T: tail_vertex1 tail_vertex2 ... H: head_vertex1 head_vertex2 ...
```

**Example:** `data/test_small`

### 2. Processed Format (After Preprocessing)
Multiple files with specific suffixes:
- `<name>-vertexSet`: Hyperedge definitions
- `<name>-vOutSet`: Vertex out-degree information
- `<name>-vInSet`: Vertex in-degree information
- `<name>-tailSet`: Tail vertices of hyperedges
- `<name>-headSet`: Head vertices of hyperedges

**Example:** `result/baseline/test_small-*`

## Usage

### Basic Usage

```bash
# For raw format (input data)
python validate_dataset.py <data_directory> <dataset_name>

# Examples:
python validate_dataset.py data/ test_small
python validate_dataset.py data/ test_5k_random
python validate_dataset.py data/ test_70k_clustered

# For processed format (after preprocessing)
python validate_dataset.py result/baseline/ test_small
python validate_dataset.py result/e_reorder/ test_5k_random
```

### Using Shell Scripts

**Linux/WSL:**
```bash
./validate_dataset.sh data/ test_small
```

**Windows PowerShell:**
```powershell
.\validate_dataset.ps1 data\ test_small
```

## What It Checks

### 1. File Existence
- Verifies that required files exist
- Automatically detects format type (raw or processed)

### 2. Data Integrity
- **Non-empty datasets**: Ensures hyperedges and vertices exist
- **Dimension consistency**: Checks that all data structures have matching dimensions
- **Empty hyperedges**: Warns about hyperedges with no vertices
- **Directed structure**: Validates tail and head vertex assignments

### 3. Statistics Computed

#### Basic Counts
- Number of vertices
- Number of hyperedges
- Total incidences (vertex-hyperedge connections)
- Graph density

#### Hyperedge Statistics
- Min/Max/Average/Median hyperedge size
- Distribution of hyperedge sizes

#### Vertex Degree Statistics
- **Out-degree**: Connections from vertex to others
  - Min/Max/Average/Median out-degree
  - Count of isolated vertices (out-degree = 0)
- **In-degree**: Connections to vertex from others
  - Min/Max/Average/Median in-degree
  - Count of isolated vertices (in-degree = 0)

#### Directed Structure
- Tail set statistics (Min/Max/Average tail size)
- Head set statistics (Min/Max/Average head size)

#### Storage Information
- Total file size in bytes and KB

## Output Example

```
======================================================================
  Directed Hypergraph Dataset Validation
======================================================================
Dataset: test_5k_random
Location: data
======================================================================

Step 1: Detecting format...
----------------------------------------------------------------------
  Format: RAW (single file)
  File: test_5k_random (148,167 bytes)

Step 2: Loading data...
----------------------------------------------------------------------
  �?Loaded 5000 hyperedges
  �?Detected 500 vertices (0-indexed)

Step 3: Validating data integrity...
----------------------------------------------------------------------
  �?Found 5000 hyperedges
  �?Found 500 vertices
  �?No empty hyperedges
  �?All hyperedges have both tail and head vertices

Step 4: Computing statistics...
----------------------------------------------------------------------
  �?Computed 25 statistics

======================================================================
  VALIDATION RESULTS
======================================================================

�?VALIDATION PASSED - Dataset is valid!

======================================================================
  DATASET STATISTICS
======================================================================

Format Type:        RAW

Basic Counts:
  Vertices:           500
  Hyperedges:         5,000
  Total Incidences:   29,979
  Density:            0.011992

Hyperedge Size Statistics:
  Min:                2
  Max:                10
  Average:            6.00
  Median:             6.0

Vertex Out-Degree Statistics:
  Min:                40
  Max:                156
  Average:            89.72
  Median:             88.0
  Isolated (out=0):   0

Vertex In-Degree Statistics:
  Min:                44
  Max:                164
  Average:            89.72
  Median:             88.5
  Isolated (in=0):    0

Directed Structure:
  Min Tail Size:      1
  Max Tail Size:      5
  Avg Tail Size:      3.04
  Min Head Size:      1
  Max Head Size:      5
  Avg Head Size:      2.96

Storage Information:
  Total File Size:    148,167 bytes (144.69 KB)

======================================================================
```

## Use Cases

### 1. Validating New Datasets
Before running experiments, validate that your dataset is properly formatted:
```bash
python validate_dataset.py data/ my_new_dataset
```

### 2. Checking Preprocessing Results
After running preprocessing tools, verify the output:
```bash
python validate_dataset.py result/baseline/ test_small
```

### 3. Comparing Dataset Characteristics
Run validation on multiple datasets to compare their properties:
```bash
python validate_dataset.py data/ test_small
python validate_dataset.py data/ test_5k_random
python validate_dataset.py data/ test_70k_clustered
```

### 4. Debugging Data Issues
If algorithms produce unexpected results, use this tool to:
- Check if data is corrupted
- Verify vertex/hyperedge counts
- Identify empty or malformed hyperedges

## Exit Codes

- **0**: Validation passed (dataset is valid)
- **1**: Validation failed (errors found)

This allows you to use the tool in scripts:
```bash
if python validate_dataset.py data/ test_small; then
    echo "Dataset is valid, proceeding..."
    ./run_preprocessing.sh
else
    echo "Dataset validation failed!"
    exit 1
fi
```

## Requirements

- Python 3.6 or later
- No additional packages required (uses only standard library)

## Troubleshooting

### "Dataset not found in either format"
- Check that the dataset name matches the file/folder name exactly
- Verify the path to the data directory is correct
- For processed format, ensure all 5 required files exist

### Unicode errors on Windows
The script includes automatic handling for Windows console encoding. If you still encounter errors, try:
```powershell
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8
python validate_dataset.py ...
```

### Empty statistics
- Check if the dataset file is corrupted
- Verify the format matches the expected "T: ... H: ..." pattern
- Look for warnings about parse errors in the output

## Integration with Pipeline

This tool is designed to work seamlessly with the directed hypergraph processing pipeline:

1. **Before preprocessing**: Validate raw input data
2. **After preprocessing**: Validate processed storage formats
3. **Before experiments**: Ensure data integrity
4. **During debugging**: Diagnose data-related issues

## Additional Resources

- See `USER_GUIDE.md` for full pipeline documentation
- See `README.md` for project overview
- See dataset files in `data/` for examples


