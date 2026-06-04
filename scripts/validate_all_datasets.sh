#!/bin/bash

echo "======================================================================="
echo "  Validating All Real-World Datasets"
echo "======================================================================="
echo ""

# Change to script directory so relative paths always work
cd "$(dirname "$0")"

DATASETS="iAF1260b email-enron email-eu qna-math citation-hepth qna-server bitcoin-elliptic"
DATA_DIR="../data"

all_valid=true

for dataset in $DATASETS; do
    echo "Validating $dataset..."
    echo "-----------------------------------------------------------------------"
    
    if python3 validate_dataset.py "$DATA_DIR" "$dataset" > /dev/null 2>&1; then
        # Get key stats
        stats=$(python3 validate_dataset.py "$DATA_DIR" "$dataset" 2>&1 | grep -E "Vertices:|Hyperedges:|Density:")
        echo "�?VALID"
        echo "$stats"
        echo ""
    else
        echo "�?FAILED - Dataset may be corrupted or missing"
        echo ""
        all_valid=false
    fi
done

echo "======================================================================="
if [ "$all_valid" = true ]; then
    echo "�?All datasets validated successfully!"
    echo "Ready to run: ./run_complete_comparison.sh"
else
    echo "�?Some datasets failed validation"
    echo "Please check the datasets in $DATA_DIR/"
fi
echo "======================================================================="

