#!/bin/bash

# ==============================================================================
# Directed Hypergraph Benchmark Script
# ==============================================================================
# This script automates the complete benchmarking workflow:
# 1. Preprocessing (Baseline, E-reorder, V-reorder, E&V-reorder)
# 2. Memory Footprint Measurement
# 3. Execution Time Benchmarking (BFS, SSSP, PR, SCC)
# ==============================================================================

if [ -z "$1" ]; then
    echo "Usage: $0 <dataset_name>"
    echo "Example: $0 email-enron"
    exit 1
fi

DATASET="$1"
DATA_DIR="data"
RESULT_DIR="result"

# Ensure input data exists
if [ ! -f "$DATA_DIR/$DATASET" ]; then
    echo "ERROR: Dataset '$DATASET' not found in '$DATA_DIR/'."
    exit 1
fi

# Ensure output directories exist
mkdir -p "$RESULT_DIR/baseline"
mkdir -p "$RESULT_DIR/e_reorder"
mkdir -p "$RESULT_DIR/v_reorder"
mkdir -p "$RESULT_DIR/ev_reorder"

echo ""
echo "=========================================================================="
echo "                   BENCHMARKING DATASET: $DATASET"
echo "=========================================================================="
echo ""

# ---------------------------------------------------------
# PHASE 1: PREPROCESSING & REORDERING
# ---------------------------------------------------------
echo "[PHASE 1/3] Generating 1D-Array Formats (Preprocessing)..."

echo "  -> 1. Generating Baseline (Unordered)..."
./src/preprocess/compressDirUnordering "$DATA_DIR/" "$RESULT_DIR/baseline/" "$DATASET" > /dev/null

echo "  -> 2. Generating E-reorder (Hyperedge-only optimization)..."
./src/preprocess/reorderDirHyperedges "$DATA_DIR/" "$RESULT_DIR/e_reorder/" "$DATASET" > /dev/null

echo "  -> 3. Generating V-reorder (Vertex-only optimization)..."
./src/preprocess/reorderDirVertices "$DATA_DIR/" "$RESULT_DIR/v_reorder/" "$DATASET" > /dev/null

echo "  -> 4. Generating E&V-reorder (Dual optimization)..."
./src/preprocess/reorderDirBoth "$DATA_DIR/" "$RESULT_DIR/ev_reorder/" "$DATASET" > /dev/null

echo "  [OK] Preprocessing complete."
echo ""

# ---------------------------------------------------------
# PHASE 2: MEMORY FOOTPRINT MEASUREMENT
# ---------------------------------------------------------
echo "[PHASE 2/3] Measuring Memory Footprint..."
echo "--------------------------------------------------------------------------"

# Extract Original Memory exactly once from the Baseline
ORIGINAL_MEM=$(./src/memory_measure/measureDirMemory "$RESULT_DIR/baseline/" "$DATASET" | grep -E "Original memory" || echo "  Measurement failed.")
echo "=== [CONTROL GROUP] Original Memory (AdjList) ==="
echo "$ORIGINAL_MEM"
echo ""

echo "=== [EXPERIMENTAL GROUP] 1D-Array Compression ==="
echo "--- 1. Baseline ---"
./src/memory_measure/measureDirMemory "$RESULT_DIR/baseline/" "$DATASET" | grep -E "Total memory|True compression ratio" || echo "  Measurement failed."
echo ""

echo "--- 2. E-reorder ---"
./src/memory_measure/measureDirMemory "$RESULT_DIR/e_reorder/" "$DATASET" | grep -E "Total memory|True compression ratio" || echo "  Measurement failed."
echo ""

echo "--- 3. V-reorder ---"
./src/memory_measure/measureDirMemory "$RESULT_DIR/v_reorder/" "$DATASET" | grep -E "Total memory|True compression ratio" || echo "  Measurement failed."
echo ""

echo "--- 4. E&V-reorder ---"
./src/memory_measure/measureDirMemory "$RESULT_DIR/ev_reorder/" "$DATASET" | grep -E "Total memory|True compression ratio" || echo "  Measurement failed."
echo ""

# ---------------------------------------------------------
# PHASE 3: EXECUTION TIME BENCHMARKING
# ---------------------------------------------------------
echo "[PHASE 3/3] Benchmarking Algorithm Execution Times..."

ALGORITHMS=("BFS" "PR" "SCC")

for ALG in "${ALGORITHMS[@]}"; do
    echo "=========================================================================="
    echo "  ALGORITHM: $ALG"
    echo "=========================================================================="
    
    printf "  %-35s : " "[1/5] AdjList (Traditional)"
    ./src/apps/${ALG}DirAdjList "$DATA_DIR/" "$DATASET" | grep "$DATASET:" | awk -F': ' '{print $2}' || echo "Failed"
    
    printf "  %-35s : " "[2/5] OneDimArray (Baseline)"
    ./src/apps/${ALG}DirOneDimArray "$RESULT_DIR/baseline/" "$DATASET" | grep "$DATASET:" | awk -F': ' '{print $2}' || echo "Failed"
    
    printf "  %-35s : " "[3/5] OneDimArray (E-reorder)"
    ./src/apps/${ALG}DirOneDimArray "$RESULT_DIR/e_reorder/" "$DATASET" | grep "$DATASET:" | awk -F': ' '{print $2}' || echo "Failed"
    
    printf "  %-35s : " "[4/5] OneDimArray (V-reorder)"
    ./src/apps/${ALG}DirOneDimArray "$RESULT_DIR/v_reorder/" "$DATASET" | grep "$DATASET:" | awk -F': ' '{print $2}' || echo "Failed"
    
    printf "  %-35s : " "[5/5] OneDimArray (E&V-reorder)"
    ./src/apps/${ALG}DirOneDimArray "$RESULT_DIR/ev_reorder/" "$DATASET" | grep "$DATASET:" | awk -F': ' '{print $2}' || echo "Failed"
    
    echo ""
done

echo "=========================================================================="
echo "                       BENCHMARK COMPLETE"
echo "=========================================================================="
