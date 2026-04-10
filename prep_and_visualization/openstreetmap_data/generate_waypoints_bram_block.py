def generate_standard_verilog():
    partitions = [0, 1]
    banks = range(32)
    output = []

    output.append("module waypoints_bram_block (")
    output.append("    input  wire        clk,")
    output.append("    input  wire        reset,")
    output.append("")

    # --- PORT GENERATION (Using HLS/AXI BRAM naming) ---
    for p in partitions:
        output.append(f"    // ============================================================")
        output.append(f"    // PARTITION {p} (Banks 0 to 31)")
        output.append(f"    // ============================================================")
        for b in banks:
            prefix = f"waypoints_{p}_{b}"
            output.append(f"    // -------- bank {prefix} --------")
            output.append(f"    input  wire [5:0]  {prefix}_Addr_A,")
            output.append(f"    input  wire        {prefix}_EN_A,")
            output.append(f"    input  wire        {prefix}_WEN_A,")
            output.append(f"    input  wire [77:0] {prefix}_Din_A,")

            # Comma logic for the final port
            comma = "," if not (p == 1 and b == 31) else ""
            output.append(f"    output wire [77:0] {prefix}_Dout_A{comma}")
            output.append("")

    output.append(");")
    output.append("\n    // --- INSTANTIATION LOGIC ---")
    for p in partitions:
        for b in banks:
            prefix = f"waypoints_{p}_{b}"
            inst = (f"    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_{prefix} ("
                    f".waypoints_Clk_A(clk), .waypoints_Rst_A(reset), "
                    f".waypoints_Addr_A({prefix}_Addr_A), .waypoints_EN_A({prefix}_EN_A), "
                    f".waypoints_WEN_A({prefix}_WEN_A), .waypoints_Din_A({prefix}_Din_A), "
                    f".waypoints_Dout_A({prefix}_Dout_A));")
            output.append(inst)

    output.append("\nendmodule")

    with open("waypoints_bram_block.v", "w") as f:
        f.write("\n".join(output))


def generate_updated_top_wrapper():
    partitions = [0, 1]
    banks = range(32)
    v = []

    v.append("// --- Updated Waypoint Interconnect Wires (HLS Naming) ---")
    for p in partitions:
        for b in banks:
            prefix = f"w_{p}_{b}"
            v.append(
                f"    wire [5:0]  {prefix}_Addr_A; wire {prefix}_EN_A; wire {prefix}_WEN_A; wire [77:0] {prefix}_Din_A; wire [77:0] {prefix}_Dout_A;")

    v.append("\n// --- Memory Block Instance ---")
    v.append("    waypoints_bram_block u_waypoints_mem (")
    v.append("        .clk(ap_clk), .reset(~ap_rst_n),")
    for p in partitions:
        for b in banks:
            comma = "," if not (p == 1 and b == 31) else ""
            v.append(
                f"        .waypoints_{p}_{b}_Addr_A(w_{p}_{b}_Addr_A), .waypoints_{p}_{b}_EN_A(w_{p}_{b}_EN_A), .waypoints_{p}_{b}_WEN_A(w_{p}_{b}_WEN_A), .waypoints_{p}_{b}_Din_A(w_{p}_{b}_Din_A), .waypoints_{p}_{b}_Dout_A(w_{p}_{b}_Dout_A){comma}")
    v.append("    );")

    return "\n".join(v)


def generate_standard_top_logic():
    partitions = [0, 1]
    banks = range(32)
    output = []

    # 1. GENERATE INTERNAL INTERCONNECT WIRES
    output.append("// --- Standard Waypoint Interconnect Wires ---")
    for p in partitions:
        for b in banks:
            prefix = f"w_{p}_{b}"
            # Unified standard naming for all internal routing wires
            output.append(
                f"    wire [5:0]  {prefix}_Addr_A; wire {prefix}_EN_A; wire {prefix}_WEN_A; wire [77:0] {prefix}_Din_A; wire [77:0] {prefix}_Dout_A;")

    output.append("\n// ------------------------------------------------------------")
    output.append("// 2. MEMORY BLOCK INSTANTIATION (Standard Naming)")
    output.append("// ------------------------------------------------------------")
    output.append("    waypoints_bram_block u_waypoints_mem (")
    output.append("        .clk(ap_clk),")
    output.append("        .reset(~ap_rst_n),")
    for p in partitions:
        for b in banks:
            # Map the block ports to our standard interconnect wires
            port = f"waypoints_{p}_{b}"
            wire = f"w_{p}_{b}"
            comma = "," if not (p == 1 and b == 31) else ""
            output.append(
                f"        .{port}_Addr_A({wire}_Addr_A), .{port}_EN_A({wire}_EN_A), .{port}_WEN_A({wire}_WEN_A), .{port}_Din_A({wire}_Din_A), .{port}_Dout_A({wire}_Dout_A){comma}")
    output.append("    );\n")

    output.append("// ------------------------------------------------------------")
    output.append("// 3. HLS CORE PORT MAPPING (Standard Naming)")
    output.append("// ------------------------------------------------------------")
    # This section goes inside your de_cheb_chaos_path_plan u_hls_core (...) instantiation
    for p in partitions:
        for b in banks:
            port = f"waypoints_{p}_{b}"
            wire = f"w_{p}_{b}"
            # HLS expects these exact names for its BRAM interfaces
            output.append(
                f"        .{port}_Addr_A({wire}_Addr_A), .{port}_EN_A({wire}_EN_A), .{port}_WEN_A({wire}_WEN_A), .{port}_Din_A({wire}_Din_A), .{port}_Dout_A({wire}_Dout_A),")
            output.append(
                f"        .{port}_Clk_A(), .{port}_Rst_A(),")  # Tying off HLS-side Clks/Rsts if handled by top

    return "\n".join(output)


def generate_extra_mem_logic():
    # Configuration for the three non-waypoint blocks
    mem_configs = [
        {"name": "chaos", "port_prefix": "chaos_seq", "addr_w": 9, "data_w": 64},
        {"name": "dimensions", "port_prefix": "dimensions", "addr_w": 6, "data_w": 46},
        {"name": "rows", "port_prefix": "rows", "addr_w": 6, "data_w": 40},
    ]

    output = []

    # 1. GENERATE INTERNAL INTERCONNECT WIRES
    output.append("// --- Standard Interconnect Wires (Chaos, Dimensions, Rows) ---")
    for cfg in mem_configs:
        for p in [0, 1]:
            name = f"{cfg['name']}_{p}"
            aw = cfg['addr_w']
            dw = cfg['data_w']
            output.append(
                f"    wire [{aw - 1}:0] {name}_Addr_A; wire {name}_EN_A; wire {name}_WEN_A; wire [{dw - 1}:0] {name}_Din_A; wire [{dw - 1}:0] {name}_Dout_A;")

    output.append("\n// ------------------------------------------------------------")
    output.append("// 2. MEMORY BLOCK INSTANTIATIONS (Standardized)")
    output.append("// ------------------------------------------------------------")

    for cfg in mem_configs:
        m_name = cfg['name']
        p_name = cfg['port_prefix']
        output.append(f"    {m_name}_bram_block u_{m_name}_mem (")
        output.append(f"        .clk(ap_clk), .reset(~ap_rst_n),")

        # Partition 0
        output.append(
            f"        .{p_name}_0_Addr_A({m_name}_0_Addr_A), .{p_name}_0_EN_A({m_name}_0_EN_A), .{p_name}_0_WEN_A({m_name}_0_WEN_A), .{p_name}_0_Din_A({m_name}_0_Din_A), .{p_name}_0_Dout_A({m_name}_0_Dout_A),")
        # Partition 1
        output.append(
            f"        .{p_name}_1_Addr_A({m_name}_1_Addr_A), .{p_name}_1_EN_A({m_name}_1_EN_A), .{p_name}_1_WEN_A({m_name}_1_WEN_A), .{p_name}_1_Din_A({m_name}_1_Din_A), .{p_name}_1_Dout_A({m_name}_1_Dout_A)")
        output.append(f"    );\n")

    output.append("// ------------------------------------------------------------")
    output.append("// 3. HLS CORE PORT MAPPING (Standardized)")
    output.append("// ------------------------------------------------------------")
    for cfg in mem_configs:
        m_name = cfg['name']
        p_name = cfg['port_prefix']
        for p in [0, 1]:
            port = f"{p_name}_{p}"
            wire = f"{m_name}_{p}"
            output.append(
                f"        .{port}_Addr_A({wire}_Addr_A), .{port}_EN_A({wire}_EN_A), .{port}_WEN_A({wire}_WEN_A), .{port}_Din_A({wire}_Din_A), .{port}_Dout_A({wire}_Dout_A),")
            output.append(f"        .{port}_Clk_A(), .{port}_Rst_A(),")

    return "\n".join(output)


def generate_full_hls_instantiation():
    partitions = [0, 1]
    banks = range(32)
    mem_configs = [
        {"port": "chaos_seq", "wire": "chaos_seq"},
        {"port": "dimensions", "wire": "dimensions"},
        {"port": "rows", "wire": "rows"},
    ]

    v = []
    v.append("// ------------------------------------------------------------")
    v.append("// HLS CORE INSTANTIATION (Auto-Generated)")
    v.append("// ------------------------------------------------------------")
    v.append("    de_cheb_chaos_path_plan u_hls_core (")
    v.append("        .ap_clk(ap_clk),")
    v.append("        .ap_rst_n(ap_rst_n),")

    # AXI-Stream Mapping
    v.append("\n        // AXI-Stream Interfaces")
    v.append("        .init_stream_TDATA(init_stream_TDATA),")
    v.append("        .init_stream_TVALID(init_stream_TVALID),")
    v.append("        .init_stream_TREADY(init_stream_TREADY),")
    v.append("        .init_stream_TLAST(init_stream_TLAST),")
    v.append("        .init_stream_TKEEP(16'hFFFF), // Assuming 128-bit bus")
    v.append("        .init_stream_TSTRB(16'hFFFF),")

    v.append("\n        .out_stream_TDATA(out_stream_TDATA),")
    v.append("        .out_stream_TVALID(out_stream_TVALID),")
    v.append("        .out_stream_TREADY(out_stream_TREADY),")
    v.append("        .out_stream_TLAST(out_stream_TLAST),")
    v.append("        .out_stream_TKEEP(),")
    v.append("        .out_stream_TSTRB(),")

    # Waypoints Mapping (Banks 0-31 for Partitions 0-1)
    v.append("\n        // Waypoint Memory Banks")
    for p in partitions:
        for b in banks:
            port = f"waypoints_{p}_{b}"
            wire = f"w_{p}_{b}"
            v.append(f"        .{port}_Addr_A({wire}_Addr_A), .{port}_EN_A({wire}_EN_A), .{port}_WEN_A({wire}_WEN_A),")
            v.append(f"        .{port}_Din_A({wire}_Din_A),   .{port}_Dout_A({wire}_Dout_A),")
            v.append(f"        .{port}_Clk_A(), .{port}_Rst_A(),")

    # Chaos, Dimensions, Rows Mapping
    v.append("\n        // Chaos, Dimensions, and Rows Memories")
    for cfg in mem_configs:
        for p in [0, 1]:
            port = f"{cfg['port']}_{p}"
            wire = f"{cfg['wire']}_{p}"
            v.append(f"        .{port}_Addr_A({wire}_Addr_A), .{port}_EN_A({wire}_EN_A), .{port}_WEN_A({wire}_WEN_A),")
            v.append(f"        .{port}_Din_A({wire}_Din_A),   .{port}_Dout_A({wire}_Dout_A),")
            v.append(f"        .{port}_Clk_A(), .{port}_Rst_A(),")

    # AXI-Lite Control Bus
    v.append("\n        // AXI-Lite Control Bus")
    v.append(
        "        .s_axi_CTRL_BUS_AWVALID(s_axi_CTRL_BUS_AWVALID), .s_axi_CTRL_BUS_AWREADY(s_axi_CTRL_BUS_AWREADY), .s_axi_CTRL_BUS_AWADDR(s_axi_CTRL_BUS_AWADDR),")
    v.append(
        "        .s_axi_CTRL_BUS_WVALID(s_axi_CTRL_BUS_WVALID),   .s_axi_CTRL_BUS_WREADY(s_axi_CTRL_BUS_WREADY),   .s_axi_CTRL_BUS_WDATA(s_axi_CTRL_BUS_WDATA),")
    v.append(
        "        .s_axi_CTRL_BUS_WSTRB(s_axi_CTRL_BUS_WSTRB),     .s_axi_CTRL_BUS_ARVALID(s_axi_CTRL_BUS_ARVALID), .s_axi_CTRL_BUS_ARREADY(s_axi_CTRL_BUS_ARREADY),")
    v.append(
        "        .s_axi_CTRL_BUS_ARADDR(s_axi_CTRL_BUS_ARADDR),   .s_axi_CTRL_BUS_RVALID(s_axi_CTRL_BUS_RVALID),   .s_axi_CTRL_BUS_RREADY(s_axi_CTRL_BUS_RREADY),")
    v.append(
        "        .s_axi_CTRL_BUS_RDATA(s_axi_CTRL_BUS_RDATA),     .s_axi_CTRL_BUS_RRESP(s_axi_CTRL_BUS_RRESP),     .s_axi_CTRL_BUS_BVALID(s_axi_CTRL_BUS_BVALID),")
    v.append("        .s_axi_CTRL_BUS_BREADY(s_axi_CTRL_BUS_BREADY),   .s_axi_CTRL_BUS_BRESP(s_axi_CTRL_BUS_BRESP),")
    v.append("        .interrupt(interrupt)")
    v.append("    );")

    return "\n".join(v)


print(generate_full_hls_instantiation())


if __name__ == "__main__":
    # generate_standard_verilog()
    # print("Generated waypoints_bram_block.v with HLS/AXI standard naming.")
    # print(generate_updated_top_wrapper()) # Uncomment to see the top-level wires
    # result = generate_standard_top_logic()
    # print(result)
    # print(generate_extra_mem_logic())
    generate_full_hls_instantiation()