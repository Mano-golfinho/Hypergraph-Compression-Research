import sys
import re

def process_file(filepath):
    vertices = set()
    hyperedges = 0
    
    try:
        with open(filepath, 'r') as f:
            for line in f:
                hyperedges += 1
                # Extract all numbers
                # Format is T: ... H: ...
                # We just need all integers in the line
                parts = re.findall(r'\d+', line)
                for p in parts:
                    vertices.add(int(p))
        
        print(f"File: {filepath}")
        print(f"Hyperedges (|E|): {hyperedges}")
        print(f"Vertices (|V|): {len(vertices)}")
        print("-" * 20)
        
    except Exception as e:
        print(f"Error processing {filepath}: {e}")

if __name__ == "__main__":
    for arg in sys.argv[1:]:
        process_file(arg)
