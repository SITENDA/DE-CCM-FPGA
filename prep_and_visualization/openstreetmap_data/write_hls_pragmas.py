def generate_hls_pragmas():
    # Configuration
    num_brams = 32
    directions = ["forward", "backward"]

    # Template for the pragmas
    # We use RAM_T2P (True Dual Port) as requested in your snippet
    storage_template = "#pragma HLS bind_storage variable={name} type=RAM_T2P impl=BRAM"
    partition_template = "#pragma HLS ARRAY_PARTITION variable={name} cyclic factor=2 dim=2"

    print("/* Auto-generated HLS Pragmas for Connectivity BRAMs */\n")

    for direction in directions:
        print(f"// --- {direction.upper()} CONNECTIVITY INDEX PRAGMAS ---")
        for i in range(num_brams):
            var_name = f"{direction}_conn_index_{i}"

            # Print Storage Binding
            print(storage_template.format(name=var_name))

            # Print Array Partitioning
            print(partition_template.format(name=var_name))

            # Add a small newline for readability between BRAM groups
            print("")
        print("-" * 60 + "\n")


def generate_connectivity_declarations():
    num_brams = 32
    directions = ["forward", "backward"]

    # Column width for alignment
    name_width = 32

    print("/" + "*" * 70)
    print(" * HEADER DECLARATIONS (Copy to env_memory.h)")
    print(" " + "*" * 70 + "/")

    for direct in directions:
        print(f"\n// --- {direct.upper()} Connectivity Index Memories ---")
        for i in range(num_brams):
            var_name = f"{direct}_conn_index_{i}"
            # Format: extern ConnIndex name [MAX_DIMENSIONS][MAX_POINTS_PER_DIM];
            print(f"extern ConnIndex    {var_name:<{name_width}} [MAX_DIMENSIONS][MAX_POINTS_PER_DIM];")

    print("\n\n" + "/" + "*" * 70)
    print(" * GLOBAL DEFINITIONS (Copy to env_memory.cpp / Global Space)")
    print(" " + "*" * 70 + "/")

    for direct in directions:
        print(f"\n// --- {direct.upper()} Definitions ---")
        for i in range(num_brams):
            var_name = f"{direct}_conn_index_{i}"
            print(f"ConnIndex    {var_name:<{name_width}} [MAX_DIMENSIONS][MAX_POINTS_PER_DIM];")


if __name__ == "__main__":
    # generate_hls_pragmas()
    generate_connectivity_declarations()