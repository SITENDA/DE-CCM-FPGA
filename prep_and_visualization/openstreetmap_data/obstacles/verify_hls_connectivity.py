import pandas as pd
import re

def verify_hls_connectivity(log_path, csv_path):
    # 1. Load the original CSV Ground Truth
    df = pd.read_csv(csv_path)
    # Create a lookup: (dim, loc) -> connectivity_string
    truth = {(int(row['dimension_id']), int(row['local_id'])): str(row['connectivity_string'])
             for _, row in df.iterrows()}

    # 2. Updated Regex Patterns
    # Added ".*?" to handle the [HOP X] tag before "Dim:"
    parent_pattern = re.compile(
        r"\[TAG_CONN_STR_DIM_ID_LOC_ID\].*?Dim:\s+(?P<d>\d+)\s+\|\s+Loc:\s+(?P<l>\d+)"
    )
    # Matches the found neighbor: [HOP 0] Found Neighbor...
    neighbor_pattern = re.compile(
        r"\[HOP\s+(?P<hop>\d+)\] Found Neighbor -> Dim:\s+(?P<td>\d+), Loc:\s+(?P<tl>\d+) \| Offset: \(dx:(?P<dx>\d+), dy:(?P<dy>-?\d+)\)"
    )

    errors = 0
    current_parent_coords = None
    current_parent_mask = None

    print(f"{'Hop':<5} | {'Parent':<10} | {'Status':<10} | {'Details'}")
    print("-" * 85)

    with open(log_path, 'r') as f:
        for line in f:
            # Check if this line defines a new Parent Node
            parent_match = parent_pattern.search(line)
            if parent_match:
                d, l = int(parent_match.group('d')), int(parent_match.group('l'))
                current_parent_coords = (d, l)
                current_parent_mask = truth.get(current_parent_coords)
                continue

            # Check if this line defines a neighbor found by HLS
            neigh_match = neighbor_pattern.search(line)
            if neigh_match:
                hop = neigh_match.group('hop')

                if current_parent_coords is None:
                    # Occurs if logs are truncated or start mid-stream
                    continue

                if current_parent_mask is None:
                    print(f"{hop:<5} | {str(current_parent_coords):<10} | FAIL       | Node not found in CSV!")
                    errors += 1
                    continue

                dx = int(neigh_match.group('dx'))
                dy = int(neigh_match.group('dy'))

                # 3. Corrected Bit Index Mapping
                # Hardware bit 0 is LSB (right side of string).
                # CSV string index 0 is left side.
                bit_idx = dx * 5 + (dy + 2)

                if 0 <= bit_idx < 25:
                    # FIX: Map HLS bit significance to Python string index
                    # bit_idx 0   -> mask[24]
                    # bit_idx 24  -> mask[0]
                    bit_val = current_parent_mask[24 - bit_idx]
                else:
                    bit_val = '0'
                    print(f"{hop:<5} | {str(current_parent_coords):<10} | OOB ERROR  | bit_idx {bit_idx} invalid")

                if bit_val == '0':
                    print(f"{hop:<5} | {str(current_parent_coords):<10} | BIT ERROR  | Found dx:{dx} dy:{dy} (Bit {bit_idx}) but CSV says 0")
                    errors += 1

    print("-" * 85)
    if errors == 0:
        print("✅ SUCCESS: All hardware-found neighbors are valid according to the CSV masks.")
    else:
        print(f"❌ FAILED: Found {errors} discrepancies.")


if __name__ == "__main__":
    # Ensure these paths are correct for your environment
    verify_hls_connectivity("output/streamed_logs.log", "output/kernel_connectivity_D30.csv")