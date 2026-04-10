import pandas as pd
import struct


def convert_csv_to_binary(csv_input, bin_output):
    # 1. Read the CSV
    df = pd.read_csv(csv_input)

    # 2. Open binary file for writing
    with open(bin_output, "wb") as f:
        for _, row in df.iterrows():
            # Extract and sanitize values
            x0 = float(row['x_0'])
            y0 = float(row['y_0'])
            conn_str_int = int(str(row['connectivity_string']), 2) & 0x1FFFFFF  # Mask to 25 bits
            dim_id = int(row['dimension_id']) & 0xFF
            loc_id = int(row['local_id']) & 0xFF
            is_corner = 1 if int(row['is_corner']) > 0 else 0
            num_pts = int(row['num_points_per_dim']) & 0xFF

            # --- BIT PACKING LOGIC (Matching HLS) ---
            # Convert floats to raw 32-bit integers
            x_raw = struct.unpack('<I', struct.pack('<f', x0))[0]
            y_raw = struct.unpack('<I', struct.pack('<f', y0))[0]

            # Assemble the 128-bit word
            # [0 - 31]  : x0
            # [32 - 63] : y0
            # [64 - 88] : connectivity_string
            # [89 - 96] : dimension_id
            # [97 - 104]: local_id
            # [105]     : is_corner
            # [106-113] : num_points_per_dim

            packed_val = (x_raw)
            packed_val |= (y_raw << 32)
            packed_val |= (conn_str_int << 64)
            packed_val |= (dim_id << 89)
            packed_val |= (loc_id << 97)
            packed_val |= (is_corner << 105)
            packed_val |= (num_pts << 106)

            # 3. Write as 16 bytes (128 bits)
            # <Q = Unsigned Long Long (64 bits). We write two of them for 128 bits.
            low_64 = packed_val & 0xFFFFFFFFFFFFFFFF
            high_64 = (packed_val >> 64) & 0xFFFFFFFFFFFFFFFF

            f.write(struct.pack('<QQ', low_64, high_64))

    print(f"✔ Successfully converted {len(df)} points to {bin_output}")
    print(f"Format: 128-bit PackedSearchPoint (16 bytes per entry)")


if __name__ == "__main__":
    convert_csv_to_binary("output/kernel_connectivity_D30.csv", "WPTS.BIN")