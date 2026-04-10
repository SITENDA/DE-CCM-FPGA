module waypoints_bram_block (
    input  wire        clk,
    input  wire        reset,

    // ============================================================
    // PARTITION 0 (Banks 0 to 31)
    // ============================================================
    // -------- bank waypoints_0_0 --------
    input  wire [5:0]  waypoints_0_0_Addr_A,
    input  wire        waypoints_0_0_EN_A,
    input  wire        waypoints_0_0_WEN_A,
    input  wire [77:0] waypoints_0_0_Din_A,
    output wire [77:0] waypoints_0_0_Dout_A,

    // -------- bank waypoints_0_1 --------
    input  wire [5:0]  waypoints_0_1_Addr_A,
    input  wire        waypoints_0_1_EN_A,
    input  wire        waypoints_0_1_WEN_A,
    input  wire [77:0] waypoints_0_1_Din_A,
    output wire [77:0] waypoints_0_1_Dout_A,

    // -------- bank waypoints_0_2 --------
    input  wire [5:0]  waypoints_0_2_Addr_A,
    input  wire        waypoints_0_2_EN_A,
    input  wire        waypoints_0_2_WEN_A,
    input  wire [77:0] waypoints_0_2_Din_A,
    output wire [77:0] waypoints_0_2_Dout_A,

    // -------- bank waypoints_0_3 --------
    input  wire [5:0]  waypoints_0_3_Addr_A,
    input  wire        waypoints_0_3_EN_A,
    input  wire        waypoints_0_3_WEN_A,
    input  wire [77:0] waypoints_0_3_Din_A,
    output wire [77:0] waypoints_0_3_Dout_A,

    // -------- bank waypoints_0_4 --------
    input  wire [5:0]  waypoints_0_4_Addr_A,
    input  wire        waypoints_0_4_EN_A,
    input  wire        waypoints_0_4_WEN_A,
    input  wire [77:0] waypoints_0_4_Din_A,
    output wire [77:0] waypoints_0_4_Dout_A,

    // -------- bank waypoints_0_5 --------
    input  wire [5:0]  waypoints_0_5_Addr_A,
    input  wire        waypoints_0_5_EN_A,
    input  wire        waypoints_0_5_WEN_A,
    input  wire [77:0] waypoints_0_5_Din_A,
    output wire [77:0] waypoints_0_5_Dout_A,

    // -------- bank waypoints_0_6 --------
    input  wire [5:0]  waypoints_0_6_Addr_A,
    input  wire        waypoints_0_6_EN_A,
    input  wire        waypoints_0_6_WEN_A,
    input  wire [77:0] waypoints_0_6_Din_A,
    output wire [77:0] waypoints_0_6_Dout_A,

    // -------- bank waypoints_0_7 --------
    input  wire [5:0]  waypoints_0_7_Addr_A,
    input  wire        waypoints_0_7_EN_A,
    input  wire        waypoints_0_7_WEN_A,
    input  wire [77:0] waypoints_0_7_Din_A,
    output wire [77:0] waypoints_0_7_Dout_A,

    // -------- bank waypoints_0_8 --------
    input  wire [5:0]  waypoints_0_8_Addr_A,
    input  wire        waypoints_0_8_EN_A,
    input  wire        waypoints_0_8_WEN_A,
    input  wire [77:0] waypoints_0_8_Din_A,
    output wire [77:0] waypoints_0_8_Dout_A,

    // -------- bank waypoints_0_9 --------
    input  wire [5:0]  waypoints_0_9_Addr_A,
    input  wire        waypoints_0_9_EN_A,
    input  wire        waypoints_0_9_WEN_A,
    input  wire [77:0] waypoints_0_9_Din_A,
    output wire [77:0] waypoints_0_9_Dout_A,

    // -------- bank waypoints_0_10 --------
    input  wire [5:0]  waypoints_0_10_Addr_A,
    input  wire        waypoints_0_10_EN_A,
    input  wire        waypoints_0_10_WEN_A,
    input  wire [77:0] waypoints_0_10_Din_A,
    output wire [77:0] waypoints_0_10_Dout_A,

    // -------- bank waypoints_0_11 --------
    input  wire [5:0]  waypoints_0_11_Addr_A,
    input  wire        waypoints_0_11_EN_A,
    input  wire        waypoints_0_11_WEN_A,
    input  wire [77:0] waypoints_0_11_Din_A,
    output wire [77:0] waypoints_0_11_Dout_A,

    // -------- bank waypoints_0_12 --------
    input  wire [5:0]  waypoints_0_12_Addr_A,
    input  wire        waypoints_0_12_EN_A,
    input  wire        waypoints_0_12_WEN_A,
    input  wire [77:0] waypoints_0_12_Din_A,
    output wire [77:0] waypoints_0_12_Dout_A,

    // -------- bank waypoints_0_13 --------
    input  wire [5:0]  waypoints_0_13_Addr_A,
    input  wire        waypoints_0_13_EN_A,
    input  wire        waypoints_0_13_WEN_A,
    input  wire [77:0] waypoints_0_13_Din_A,
    output wire [77:0] waypoints_0_13_Dout_A,

    // -------- bank waypoints_0_14 --------
    input  wire [5:0]  waypoints_0_14_Addr_A,
    input  wire        waypoints_0_14_EN_A,
    input  wire        waypoints_0_14_WEN_A,
    input  wire [77:0] waypoints_0_14_Din_A,
    output wire [77:0] waypoints_0_14_Dout_A,

    // -------- bank waypoints_0_15 --------
    input  wire [5:0]  waypoints_0_15_Addr_A,
    input  wire        waypoints_0_15_EN_A,
    input  wire        waypoints_0_15_WEN_A,
    input  wire [77:0] waypoints_0_15_Din_A,
    output wire [77:0] waypoints_0_15_Dout_A,

    // -------- bank waypoints_0_16 --------
    input  wire [5:0]  waypoints_0_16_Addr_A,
    input  wire        waypoints_0_16_EN_A,
    input  wire        waypoints_0_16_WEN_A,
    input  wire [77:0] waypoints_0_16_Din_A,
    output wire [77:0] waypoints_0_16_Dout_A,

    // -------- bank waypoints_0_17 --------
    input  wire [5:0]  waypoints_0_17_Addr_A,
    input  wire        waypoints_0_17_EN_A,
    input  wire        waypoints_0_17_WEN_A,
    input  wire [77:0] waypoints_0_17_Din_A,
    output wire [77:0] waypoints_0_17_Dout_A,

    // -------- bank waypoints_0_18 --------
    input  wire [5:0]  waypoints_0_18_Addr_A,
    input  wire        waypoints_0_18_EN_A,
    input  wire        waypoints_0_18_WEN_A,
    input  wire [77:0] waypoints_0_18_Din_A,
    output wire [77:0] waypoints_0_18_Dout_A,

    // -------- bank waypoints_0_19 --------
    input  wire [5:0]  waypoints_0_19_Addr_A,
    input  wire        waypoints_0_19_EN_A,
    input  wire        waypoints_0_19_WEN_A,
    input  wire [77:0] waypoints_0_19_Din_A,
    output wire [77:0] waypoints_0_19_Dout_A,

    // -------- bank waypoints_0_20 --------
    input  wire [5:0]  waypoints_0_20_Addr_A,
    input  wire        waypoints_0_20_EN_A,
    input  wire        waypoints_0_20_WEN_A,
    input  wire [77:0] waypoints_0_20_Din_A,
    output wire [77:0] waypoints_0_20_Dout_A,

    // -------- bank waypoints_0_21 --------
    input  wire [5:0]  waypoints_0_21_Addr_A,
    input  wire        waypoints_0_21_EN_A,
    input  wire        waypoints_0_21_WEN_A,
    input  wire [77:0] waypoints_0_21_Din_A,
    output wire [77:0] waypoints_0_21_Dout_A,

    // -------- bank waypoints_0_22 --------
    input  wire [5:0]  waypoints_0_22_Addr_A,
    input  wire        waypoints_0_22_EN_A,
    input  wire        waypoints_0_22_WEN_A,
    input  wire [77:0] waypoints_0_22_Din_A,
    output wire [77:0] waypoints_0_22_Dout_A,

    // -------- bank waypoints_0_23 --------
    input  wire [5:0]  waypoints_0_23_Addr_A,
    input  wire        waypoints_0_23_EN_A,
    input  wire        waypoints_0_23_WEN_A,
    input  wire [77:0] waypoints_0_23_Din_A,
    output wire [77:0] waypoints_0_23_Dout_A,

    // -------- bank waypoints_0_24 --------
    input  wire [5:0]  waypoints_0_24_Addr_A,
    input  wire        waypoints_0_24_EN_A,
    input  wire        waypoints_0_24_WEN_A,
    input  wire [77:0] waypoints_0_24_Din_A,
    output wire [77:0] waypoints_0_24_Dout_A,

    // -------- bank waypoints_0_25 --------
    input  wire [5:0]  waypoints_0_25_Addr_A,
    input  wire        waypoints_0_25_EN_A,
    input  wire        waypoints_0_25_WEN_A,
    input  wire [77:0] waypoints_0_25_Din_A,
    output wire [77:0] waypoints_0_25_Dout_A,

    // -------- bank waypoints_0_26 --------
    input  wire [5:0]  waypoints_0_26_Addr_A,
    input  wire        waypoints_0_26_EN_A,
    input  wire        waypoints_0_26_WEN_A,
    input  wire [77:0] waypoints_0_26_Din_A,
    output wire [77:0] waypoints_0_26_Dout_A,

    // -------- bank waypoints_0_27 --------
    input  wire [5:0]  waypoints_0_27_Addr_A,
    input  wire        waypoints_0_27_EN_A,
    input  wire        waypoints_0_27_WEN_A,
    input  wire [77:0] waypoints_0_27_Din_A,
    output wire [77:0] waypoints_0_27_Dout_A,

    // -------- bank waypoints_0_28 --------
    input  wire [5:0]  waypoints_0_28_Addr_A,
    input  wire        waypoints_0_28_EN_A,
    input  wire        waypoints_0_28_WEN_A,
    input  wire [77:0] waypoints_0_28_Din_A,
    output wire [77:0] waypoints_0_28_Dout_A,

    // -------- bank waypoints_0_29 --------
    input  wire [5:0]  waypoints_0_29_Addr_A,
    input  wire        waypoints_0_29_EN_A,
    input  wire        waypoints_0_29_WEN_A,
    input  wire [77:0] waypoints_0_29_Din_A,
    output wire [77:0] waypoints_0_29_Dout_A,

    // -------- bank waypoints_0_30 --------
    input  wire [5:0]  waypoints_0_30_Addr_A,
    input  wire        waypoints_0_30_EN_A,
    input  wire        waypoints_0_30_WEN_A,
    input  wire [77:0] waypoints_0_30_Din_A,
    output wire [77:0] waypoints_0_30_Dout_A,

    // -------- bank waypoints_0_31 --------
    input  wire [5:0]  waypoints_0_31_Addr_A,
    input  wire        waypoints_0_31_EN_A,
    input  wire        waypoints_0_31_WEN_A,
    input  wire [77:0] waypoints_0_31_Din_A,
    output wire [77:0] waypoints_0_31_Dout_A,

    // ============================================================
    // PARTITION 1 (Banks 0 to 31)
    // ============================================================
    // -------- bank waypoints_1_0 --------
    input  wire [5:0]  waypoints_1_0_Addr_A,
    input  wire        waypoints_1_0_EN_A,
    input  wire        waypoints_1_0_WEN_A,
    input  wire [77:0] waypoints_1_0_Din_A,
    output wire [77:0] waypoints_1_0_Dout_A,

    // -------- bank waypoints_1_1 --------
    input  wire [5:0]  waypoints_1_1_Addr_A,
    input  wire        waypoints_1_1_EN_A,
    input  wire        waypoints_1_1_WEN_A,
    input  wire [77:0] waypoints_1_1_Din_A,
    output wire [77:0] waypoints_1_1_Dout_A,

    // -------- bank waypoints_1_2 --------
    input  wire [5:0]  waypoints_1_2_Addr_A,
    input  wire        waypoints_1_2_EN_A,
    input  wire        waypoints_1_2_WEN_A,
    input  wire [77:0] waypoints_1_2_Din_A,
    output wire [77:0] waypoints_1_2_Dout_A,

    // -------- bank waypoints_1_3 --------
    input  wire [5:0]  waypoints_1_3_Addr_A,
    input  wire        waypoints_1_3_EN_A,
    input  wire        waypoints_1_3_WEN_A,
    input  wire [77:0] waypoints_1_3_Din_A,
    output wire [77:0] waypoints_1_3_Dout_A,

    // -------- bank waypoints_1_4 --------
    input  wire [5:0]  waypoints_1_4_Addr_A,
    input  wire        waypoints_1_4_EN_A,
    input  wire        waypoints_1_4_WEN_A,
    input  wire [77:0] waypoints_1_4_Din_A,
    output wire [77:0] waypoints_1_4_Dout_A,

    // -------- bank waypoints_1_5 --------
    input  wire [5:0]  waypoints_1_5_Addr_A,
    input  wire        waypoints_1_5_EN_A,
    input  wire        waypoints_1_5_WEN_A,
    input  wire [77:0] waypoints_1_5_Din_A,
    output wire [77:0] waypoints_1_5_Dout_A,

    // -------- bank waypoints_1_6 --------
    input  wire [5:0]  waypoints_1_6_Addr_A,
    input  wire        waypoints_1_6_EN_A,
    input  wire        waypoints_1_6_WEN_A,
    input  wire [77:0] waypoints_1_6_Din_A,
    output wire [77:0] waypoints_1_6_Dout_A,

    // -------- bank waypoints_1_7 --------
    input  wire [5:0]  waypoints_1_7_Addr_A,
    input  wire        waypoints_1_7_EN_A,
    input  wire        waypoints_1_7_WEN_A,
    input  wire [77:0] waypoints_1_7_Din_A,
    output wire [77:0] waypoints_1_7_Dout_A,

    // -------- bank waypoints_1_8 --------
    input  wire [5:0]  waypoints_1_8_Addr_A,
    input  wire        waypoints_1_8_EN_A,
    input  wire        waypoints_1_8_WEN_A,
    input  wire [77:0] waypoints_1_8_Din_A,
    output wire [77:0] waypoints_1_8_Dout_A,

    // -------- bank waypoints_1_9 --------
    input  wire [5:0]  waypoints_1_9_Addr_A,
    input  wire        waypoints_1_9_EN_A,
    input  wire        waypoints_1_9_WEN_A,
    input  wire [77:0] waypoints_1_9_Din_A,
    output wire [77:0] waypoints_1_9_Dout_A,

    // -------- bank waypoints_1_10 --------
    input  wire [5:0]  waypoints_1_10_Addr_A,
    input  wire        waypoints_1_10_EN_A,
    input  wire        waypoints_1_10_WEN_A,
    input  wire [77:0] waypoints_1_10_Din_A,
    output wire [77:0] waypoints_1_10_Dout_A,

    // -------- bank waypoints_1_11 --------
    input  wire [5:0]  waypoints_1_11_Addr_A,
    input  wire        waypoints_1_11_EN_A,
    input  wire        waypoints_1_11_WEN_A,
    input  wire [77:0] waypoints_1_11_Din_A,
    output wire [77:0] waypoints_1_11_Dout_A,

    // -------- bank waypoints_1_12 --------
    input  wire [5:0]  waypoints_1_12_Addr_A,
    input  wire        waypoints_1_12_EN_A,
    input  wire        waypoints_1_12_WEN_A,
    input  wire [77:0] waypoints_1_12_Din_A,
    output wire [77:0] waypoints_1_12_Dout_A,

    // -------- bank waypoints_1_13 --------
    input  wire [5:0]  waypoints_1_13_Addr_A,
    input  wire        waypoints_1_13_EN_A,
    input  wire        waypoints_1_13_WEN_A,
    input  wire [77:0] waypoints_1_13_Din_A,
    output wire [77:0] waypoints_1_13_Dout_A,

    // -------- bank waypoints_1_14 --------
    input  wire [5:0]  waypoints_1_14_Addr_A,
    input  wire        waypoints_1_14_EN_A,
    input  wire        waypoints_1_14_WEN_A,
    input  wire [77:0] waypoints_1_14_Din_A,
    output wire [77:0] waypoints_1_14_Dout_A,

    // -------- bank waypoints_1_15 --------
    input  wire [5:0]  waypoints_1_15_Addr_A,
    input  wire        waypoints_1_15_EN_A,
    input  wire        waypoints_1_15_WEN_A,
    input  wire [77:0] waypoints_1_15_Din_A,
    output wire [77:0] waypoints_1_15_Dout_A,

    // -------- bank waypoints_1_16 --------
    input  wire [5:0]  waypoints_1_16_Addr_A,
    input  wire        waypoints_1_16_EN_A,
    input  wire        waypoints_1_16_WEN_A,
    input  wire [77:0] waypoints_1_16_Din_A,
    output wire [77:0] waypoints_1_16_Dout_A,

    // -------- bank waypoints_1_17 --------
    input  wire [5:0]  waypoints_1_17_Addr_A,
    input  wire        waypoints_1_17_EN_A,
    input  wire        waypoints_1_17_WEN_A,
    input  wire [77:0] waypoints_1_17_Din_A,
    output wire [77:0] waypoints_1_17_Dout_A,

    // -------- bank waypoints_1_18 --------
    input  wire [5:0]  waypoints_1_18_Addr_A,
    input  wire        waypoints_1_18_EN_A,
    input  wire        waypoints_1_18_WEN_A,
    input  wire [77:0] waypoints_1_18_Din_A,
    output wire [77:0] waypoints_1_18_Dout_A,

    // -------- bank waypoints_1_19 --------
    input  wire [5:0]  waypoints_1_19_Addr_A,
    input  wire        waypoints_1_19_EN_A,
    input  wire        waypoints_1_19_WEN_A,
    input  wire [77:0] waypoints_1_19_Din_A,
    output wire [77:0] waypoints_1_19_Dout_A,

    // -------- bank waypoints_1_20 --------
    input  wire [5:0]  waypoints_1_20_Addr_A,
    input  wire        waypoints_1_20_EN_A,
    input  wire        waypoints_1_20_WEN_A,
    input  wire [77:0] waypoints_1_20_Din_A,
    output wire [77:0] waypoints_1_20_Dout_A,

    // -------- bank waypoints_1_21 --------
    input  wire [5:0]  waypoints_1_21_Addr_A,
    input  wire        waypoints_1_21_EN_A,
    input  wire        waypoints_1_21_WEN_A,
    input  wire [77:0] waypoints_1_21_Din_A,
    output wire [77:0] waypoints_1_21_Dout_A,

    // -------- bank waypoints_1_22 --------
    input  wire [5:0]  waypoints_1_22_Addr_A,
    input  wire        waypoints_1_22_EN_A,
    input  wire        waypoints_1_22_WEN_A,
    input  wire [77:0] waypoints_1_22_Din_A,
    output wire [77:0] waypoints_1_22_Dout_A,

    // -------- bank waypoints_1_23 --------
    input  wire [5:0]  waypoints_1_23_Addr_A,
    input  wire        waypoints_1_23_EN_A,
    input  wire        waypoints_1_23_WEN_A,
    input  wire [77:0] waypoints_1_23_Din_A,
    output wire [77:0] waypoints_1_23_Dout_A,

    // -------- bank waypoints_1_24 --------
    input  wire [5:0]  waypoints_1_24_Addr_A,
    input  wire        waypoints_1_24_EN_A,
    input  wire        waypoints_1_24_WEN_A,
    input  wire [77:0] waypoints_1_24_Din_A,
    output wire [77:0] waypoints_1_24_Dout_A,

    // -------- bank waypoints_1_25 --------
    input  wire [5:0]  waypoints_1_25_Addr_A,
    input  wire        waypoints_1_25_EN_A,
    input  wire        waypoints_1_25_WEN_A,
    input  wire [77:0] waypoints_1_25_Din_A,
    output wire [77:0] waypoints_1_25_Dout_A,

    // -------- bank waypoints_1_26 --------
    input  wire [5:0]  waypoints_1_26_Addr_A,
    input  wire        waypoints_1_26_EN_A,
    input  wire        waypoints_1_26_WEN_A,
    input  wire [77:0] waypoints_1_26_Din_A,
    output wire [77:0] waypoints_1_26_Dout_A,

    // -------- bank waypoints_1_27 --------
    input  wire [5:0]  waypoints_1_27_Addr_A,
    input  wire        waypoints_1_27_EN_A,
    input  wire        waypoints_1_27_WEN_A,
    input  wire [77:0] waypoints_1_27_Din_A,
    output wire [77:0] waypoints_1_27_Dout_A,

    // -------- bank waypoints_1_28 --------
    input  wire [5:0]  waypoints_1_28_Addr_A,
    input  wire        waypoints_1_28_EN_A,
    input  wire        waypoints_1_28_WEN_A,
    input  wire [77:0] waypoints_1_28_Din_A,
    output wire [77:0] waypoints_1_28_Dout_A,

    // -------- bank waypoints_1_29 --------
    input  wire [5:0]  waypoints_1_29_Addr_A,
    input  wire        waypoints_1_29_EN_A,
    input  wire        waypoints_1_29_WEN_A,
    input  wire [77:0] waypoints_1_29_Din_A,
    output wire [77:0] waypoints_1_29_Dout_A,

    // -------- bank waypoints_1_30 --------
    input  wire [5:0]  waypoints_1_30_Addr_A,
    input  wire        waypoints_1_30_EN_A,
    input  wire        waypoints_1_30_WEN_A,
    input  wire [77:0] waypoints_1_30_Din_A,
    output wire [77:0] waypoints_1_30_Dout_A,

    // -------- bank waypoints_1_31 --------
    input  wire [5:0]  waypoints_1_31_Addr_A,
    input  wire        waypoints_1_31_EN_A,
    input  wire        waypoints_1_31_WEN_A,
    input  wire [77:0] waypoints_1_31_Din_A,
    output wire [77:0] waypoints_1_31_Dout_A

);

    // --- INSTANTIATION LOGIC ---
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_0 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_0_Addr_A), .waypoints_EN_A(waypoints_0_0_EN_A), .waypoints_WEN_A(waypoints_0_0_WEN_A), .waypoints_Din_A(waypoints_0_0_Din_A), .waypoints_Dout_A(waypoints_0_0_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_1 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_1_Addr_A), .waypoints_EN_A(waypoints_0_1_EN_A), .waypoints_WEN_A(waypoints_0_1_WEN_A), .waypoints_Din_A(waypoints_0_1_Din_A), .waypoints_Dout_A(waypoints_0_1_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_2 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_2_Addr_A), .waypoints_EN_A(waypoints_0_2_EN_A), .waypoints_WEN_A(waypoints_0_2_WEN_A), .waypoints_Din_A(waypoints_0_2_Din_A), .waypoints_Dout_A(waypoints_0_2_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_3 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_3_Addr_A), .waypoints_EN_A(waypoints_0_3_EN_A), .waypoints_WEN_A(waypoints_0_3_WEN_A), .waypoints_Din_A(waypoints_0_3_Din_A), .waypoints_Dout_A(waypoints_0_3_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_4 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_4_Addr_A), .waypoints_EN_A(waypoints_0_4_EN_A), .waypoints_WEN_A(waypoints_0_4_WEN_A), .waypoints_Din_A(waypoints_0_4_Din_A), .waypoints_Dout_A(waypoints_0_4_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_5 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_5_Addr_A), .waypoints_EN_A(waypoints_0_5_EN_A), .waypoints_WEN_A(waypoints_0_5_WEN_A), .waypoints_Din_A(waypoints_0_5_Din_A), .waypoints_Dout_A(waypoints_0_5_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_6 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_6_Addr_A), .waypoints_EN_A(waypoints_0_6_EN_A), .waypoints_WEN_A(waypoints_0_6_WEN_A), .waypoints_Din_A(waypoints_0_6_Din_A), .waypoints_Dout_A(waypoints_0_6_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_7 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_7_Addr_A), .waypoints_EN_A(waypoints_0_7_EN_A), .waypoints_WEN_A(waypoints_0_7_WEN_A), .waypoints_Din_A(waypoints_0_7_Din_A), .waypoints_Dout_A(waypoints_0_7_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_8 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_8_Addr_A), .waypoints_EN_A(waypoints_0_8_EN_A), .waypoints_WEN_A(waypoints_0_8_WEN_A), .waypoints_Din_A(waypoints_0_8_Din_A), .waypoints_Dout_A(waypoints_0_8_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_9 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_9_Addr_A), .waypoints_EN_A(waypoints_0_9_EN_A), .waypoints_WEN_A(waypoints_0_9_WEN_A), .waypoints_Din_A(waypoints_0_9_Din_A), .waypoints_Dout_A(waypoints_0_9_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_10 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_10_Addr_A), .waypoints_EN_A(waypoints_0_10_EN_A), .waypoints_WEN_A(waypoints_0_10_WEN_A), .waypoints_Din_A(waypoints_0_10_Din_A), .waypoints_Dout_A(waypoints_0_10_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_11 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_11_Addr_A), .waypoints_EN_A(waypoints_0_11_EN_A), .waypoints_WEN_A(waypoints_0_11_WEN_A), .waypoints_Din_A(waypoints_0_11_Din_A), .waypoints_Dout_A(waypoints_0_11_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_12 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_12_Addr_A), .waypoints_EN_A(waypoints_0_12_EN_A), .waypoints_WEN_A(waypoints_0_12_WEN_A), .waypoints_Din_A(waypoints_0_12_Din_A), .waypoints_Dout_A(waypoints_0_12_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_13 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_13_Addr_A), .waypoints_EN_A(waypoints_0_13_EN_A), .waypoints_WEN_A(waypoints_0_13_WEN_A), .waypoints_Din_A(waypoints_0_13_Din_A), .waypoints_Dout_A(waypoints_0_13_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_14 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_14_Addr_A), .waypoints_EN_A(waypoints_0_14_EN_A), .waypoints_WEN_A(waypoints_0_14_WEN_A), .waypoints_Din_A(waypoints_0_14_Din_A), .waypoints_Dout_A(waypoints_0_14_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_15 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_15_Addr_A), .waypoints_EN_A(waypoints_0_15_EN_A), .waypoints_WEN_A(waypoints_0_15_WEN_A), .waypoints_Din_A(waypoints_0_15_Din_A), .waypoints_Dout_A(waypoints_0_15_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_16 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_16_Addr_A), .waypoints_EN_A(waypoints_0_16_EN_A), .waypoints_WEN_A(waypoints_0_16_WEN_A), .waypoints_Din_A(waypoints_0_16_Din_A), .waypoints_Dout_A(waypoints_0_16_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_17 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_17_Addr_A), .waypoints_EN_A(waypoints_0_17_EN_A), .waypoints_WEN_A(waypoints_0_17_WEN_A), .waypoints_Din_A(waypoints_0_17_Din_A), .waypoints_Dout_A(waypoints_0_17_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_18 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_18_Addr_A), .waypoints_EN_A(waypoints_0_18_EN_A), .waypoints_WEN_A(waypoints_0_18_WEN_A), .waypoints_Din_A(waypoints_0_18_Din_A), .waypoints_Dout_A(waypoints_0_18_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_19 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_19_Addr_A), .waypoints_EN_A(waypoints_0_19_EN_A), .waypoints_WEN_A(waypoints_0_19_WEN_A), .waypoints_Din_A(waypoints_0_19_Din_A), .waypoints_Dout_A(waypoints_0_19_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_20 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_20_Addr_A), .waypoints_EN_A(waypoints_0_20_EN_A), .waypoints_WEN_A(waypoints_0_20_WEN_A), .waypoints_Din_A(waypoints_0_20_Din_A), .waypoints_Dout_A(waypoints_0_20_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_21 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_21_Addr_A), .waypoints_EN_A(waypoints_0_21_EN_A), .waypoints_WEN_A(waypoints_0_21_WEN_A), .waypoints_Din_A(waypoints_0_21_Din_A), .waypoints_Dout_A(waypoints_0_21_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_22 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_22_Addr_A), .waypoints_EN_A(waypoints_0_22_EN_A), .waypoints_WEN_A(waypoints_0_22_WEN_A), .waypoints_Din_A(waypoints_0_22_Din_A), .waypoints_Dout_A(waypoints_0_22_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_23 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_23_Addr_A), .waypoints_EN_A(waypoints_0_23_EN_A), .waypoints_WEN_A(waypoints_0_23_WEN_A), .waypoints_Din_A(waypoints_0_23_Din_A), .waypoints_Dout_A(waypoints_0_23_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_24 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_24_Addr_A), .waypoints_EN_A(waypoints_0_24_EN_A), .waypoints_WEN_A(waypoints_0_24_WEN_A), .waypoints_Din_A(waypoints_0_24_Din_A), .waypoints_Dout_A(waypoints_0_24_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_25 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_25_Addr_A), .waypoints_EN_A(waypoints_0_25_EN_A), .waypoints_WEN_A(waypoints_0_25_WEN_A), .waypoints_Din_A(waypoints_0_25_Din_A), .waypoints_Dout_A(waypoints_0_25_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_26 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_26_Addr_A), .waypoints_EN_A(waypoints_0_26_EN_A), .waypoints_WEN_A(waypoints_0_26_WEN_A), .waypoints_Din_A(waypoints_0_26_Din_A), .waypoints_Dout_A(waypoints_0_26_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_27 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_27_Addr_A), .waypoints_EN_A(waypoints_0_27_EN_A), .waypoints_WEN_A(waypoints_0_27_WEN_A), .waypoints_Din_A(waypoints_0_27_Din_A), .waypoints_Dout_A(waypoints_0_27_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_28 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_28_Addr_A), .waypoints_EN_A(waypoints_0_28_EN_A), .waypoints_WEN_A(waypoints_0_28_WEN_A), .waypoints_Din_A(waypoints_0_28_Din_A), .waypoints_Dout_A(waypoints_0_28_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_29 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_29_Addr_A), .waypoints_EN_A(waypoints_0_29_EN_A), .waypoints_WEN_A(waypoints_0_29_WEN_A), .waypoints_Din_A(waypoints_0_29_Din_A), .waypoints_Dout_A(waypoints_0_29_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_30 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_30_Addr_A), .waypoints_EN_A(waypoints_0_30_EN_A), .waypoints_WEN_A(waypoints_0_30_WEN_A), .waypoints_Din_A(waypoints_0_30_Din_A), .waypoints_Dout_A(waypoints_0_30_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_0_31 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_0_31_Addr_A), .waypoints_EN_A(waypoints_0_31_EN_A), .waypoints_WEN_A(waypoints_0_31_WEN_A), .waypoints_Din_A(waypoints_0_31_Din_A), .waypoints_Dout_A(waypoints_0_31_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_0 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_0_Addr_A), .waypoints_EN_A(waypoints_1_0_EN_A), .waypoints_WEN_A(waypoints_1_0_WEN_A), .waypoints_Din_A(waypoints_1_0_Din_A), .waypoints_Dout_A(waypoints_1_0_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_1 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_1_Addr_A), .waypoints_EN_A(waypoints_1_1_EN_A), .waypoints_WEN_A(waypoints_1_1_WEN_A), .waypoints_Din_A(waypoints_1_1_Din_A), .waypoints_Dout_A(waypoints_1_1_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_2 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_2_Addr_A), .waypoints_EN_A(waypoints_1_2_EN_A), .waypoints_WEN_A(waypoints_1_2_WEN_A), .waypoints_Din_A(waypoints_1_2_Din_A), .waypoints_Dout_A(waypoints_1_2_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_3 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_3_Addr_A), .waypoints_EN_A(waypoints_1_3_EN_A), .waypoints_WEN_A(waypoints_1_3_WEN_A), .waypoints_Din_A(waypoints_1_3_Din_A), .waypoints_Dout_A(waypoints_1_3_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_4 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_4_Addr_A), .waypoints_EN_A(waypoints_1_4_EN_A), .waypoints_WEN_A(waypoints_1_4_WEN_A), .waypoints_Din_A(waypoints_1_4_Din_A), .waypoints_Dout_A(waypoints_1_4_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_5 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_5_Addr_A), .waypoints_EN_A(waypoints_1_5_EN_A), .waypoints_WEN_A(waypoints_1_5_WEN_A), .waypoints_Din_A(waypoints_1_5_Din_A), .waypoints_Dout_A(waypoints_1_5_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_6 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_6_Addr_A), .waypoints_EN_A(waypoints_1_6_EN_A), .waypoints_WEN_A(waypoints_1_6_WEN_A), .waypoints_Din_A(waypoints_1_6_Din_A), .waypoints_Dout_A(waypoints_1_6_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_7 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_7_Addr_A), .waypoints_EN_A(waypoints_1_7_EN_A), .waypoints_WEN_A(waypoints_1_7_WEN_A), .waypoints_Din_A(waypoints_1_7_Din_A), .waypoints_Dout_A(waypoints_1_7_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_8 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_8_Addr_A), .waypoints_EN_A(waypoints_1_8_EN_A), .waypoints_WEN_A(waypoints_1_8_WEN_A), .waypoints_Din_A(waypoints_1_8_Din_A), .waypoints_Dout_A(waypoints_1_8_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_9 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_9_Addr_A), .waypoints_EN_A(waypoints_1_9_EN_A), .waypoints_WEN_A(waypoints_1_9_WEN_A), .waypoints_Din_A(waypoints_1_9_Din_A), .waypoints_Dout_A(waypoints_1_9_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_10 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_10_Addr_A), .waypoints_EN_A(waypoints_1_10_EN_A), .waypoints_WEN_A(waypoints_1_10_WEN_A), .waypoints_Din_A(waypoints_1_10_Din_A), .waypoints_Dout_A(waypoints_1_10_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_11 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_11_Addr_A), .waypoints_EN_A(waypoints_1_11_EN_A), .waypoints_WEN_A(waypoints_1_11_WEN_A), .waypoints_Din_A(waypoints_1_11_Din_A), .waypoints_Dout_A(waypoints_1_11_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_12 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_12_Addr_A), .waypoints_EN_A(waypoints_1_12_EN_A), .waypoints_WEN_A(waypoints_1_12_WEN_A), .waypoints_Din_A(waypoints_1_12_Din_A), .waypoints_Dout_A(waypoints_1_12_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_13 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_13_Addr_A), .waypoints_EN_A(waypoints_1_13_EN_A), .waypoints_WEN_A(waypoints_1_13_WEN_A), .waypoints_Din_A(waypoints_1_13_Din_A), .waypoints_Dout_A(waypoints_1_13_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_14 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_14_Addr_A), .waypoints_EN_A(waypoints_1_14_EN_A), .waypoints_WEN_A(waypoints_1_14_WEN_A), .waypoints_Din_A(waypoints_1_14_Din_A), .waypoints_Dout_A(waypoints_1_14_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_15 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_15_Addr_A), .waypoints_EN_A(waypoints_1_15_EN_A), .waypoints_WEN_A(waypoints_1_15_WEN_A), .waypoints_Din_A(waypoints_1_15_Din_A), .waypoints_Dout_A(waypoints_1_15_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_16 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_16_Addr_A), .waypoints_EN_A(waypoints_1_16_EN_A), .waypoints_WEN_A(waypoints_1_16_WEN_A), .waypoints_Din_A(waypoints_1_16_Din_A), .waypoints_Dout_A(waypoints_1_16_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_17 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_17_Addr_A), .waypoints_EN_A(waypoints_1_17_EN_A), .waypoints_WEN_A(waypoints_1_17_WEN_A), .waypoints_Din_A(waypoints_1_17_Din_A), .waypoints_Dout_A(waypoints_1_17_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_18 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_18_Addr_A), .waypoints_EN_A(waypoints_1_18_EN_A), .waypoints_WEN_A(waypoints_1_18_WEN_A), .waypoints_Din_A(waypoints_1_18_Din_A), .waypoints_Dout_A(waypoints_1_18_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_19 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_19_Addr_A), .waypoints_EN_A(waypoints_1_19_EN_A), .waypoints_WEN_A(waypoints_1_19_WEN_A), .waypoints_Din_A(waypoints_1_19_Din_A), .waypoints_Dout_A(waypoints_1_19_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_20 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_20_Addr_A), .waypoints_EN_A(waypoints_1_20_EN_A), .waypoints_WEN_A(waypoints_1_20_WEN_A), .waypoints_Din_A(waypoints_1_20_Din_A), .waypoints_Dout_A(waypoints_1_20_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_21 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_21_Addr_A), .waypoints_EN_A(waypoints_1_21_EN_A), .waypoints_WEN_A(waypoints_1_21_WEN_A), .waypoints_Din_A(waypoints_1_21_Din_A), .waypoints_Dout_A(waypoints_1_21_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_22 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_22_Addr_A), .waypoints_EN_A(waypoints_1_22_EN_A), .waypoints_WEN_A(waypoints_1_22_WEN_A), .waypoints_Din_A(waypoints_1_22_Din_A), .waypoints_Dout_A(waypoints_1_22_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_23 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_23_Addr_A), .waypoints_EN_A(waypoints_1_23_EN_A), .waypoints_WEN_A(waypoints_1_23_WEN_A), .waypoints_Din_A(waypoints_1_23_Din_A), .waypoints_Dout_A(waypoints_1_23_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_24 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_24_Addr_A), .waypoints_EN_A(waypoints_1_24_EN_A), .waypoints_WEN_A(waypoints_1_24_WEN_A), .waypoints_Din_A(waypoints_1_24_Din_A), .waypoints_Dout_A(waypoints_1_24_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_25 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_25_Addr_A), .waypoints_EN_A(waypoints_1_25_EN_A), .waypoints_WEN_A(waypoints_1_25_WEN_A), .waypoints_Din_A(waypoints_1_25_Din_A), .waypoints_Dout_A(waypoints_1_25_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_26 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_26_Addr_A), .waypoints_EN_A(waypoints_1_26_EN_A), .waypoints_WEN_A(waypoints_1_26_WEN_A), .waypoints_Din_A(waypoints_1_26_Din_A), .waypoints_Dout_A(waypoints_1_26_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_27 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_27_Addr_A), .waypoints_EN_A(waypoints_1_27_EN_A), .waypoints_WEN_A(waypoints_1_27_WEN_A), .waypoints_Din_A(waypoints_1_27_Din_A), .waypoints_Dout_A(waypoints_1_27_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_28 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_28_Addr_A), .waypoints_EN_A(waypoints_1_28_EN_A), .waypoints_WEN_A(waypoints_1_28_WEN_A), .waypoints_Din_A(waypoints_1_28_Din_A), .waypoints_Dout_A(waypoints_1_28_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_29 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_29_Addr_A), .waypoints_EN_A(waypoints_1_29_EN_A), .waypoints_WEN_A(waypoints_1_29_WEN_A), .waypoints_Din_A(waypoints_1_29_Din_A), .waypoints_Dout_A(waypoints_1_29_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_30 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_30_Addr_A), .waypoints_EN_A(waypoints_1_30_EN_A), .waypoints_WEN_A(waypoints_1_30_WEN_A), .waypoints_Din_A(waypoints_1_30_Din_A), .waypoints_Dout_A(waypoints_1_30_Dout_A));
    waypoint_bram_bank #(.DATA_WIDTH(78), .ADDR_WIDTH(6)) u_waypoints_1_31 (.waypoints_Clk_A(clk), .waypoints_Rst_A(reset), .waypoints_Addr_A(waypoints_1_31_Addr_A), .waypoints_EN_A(waypoints_1_31_EN_A), .waypoints_WEN_A(waypoints_1_31_WEN_A), .waypoints_Din_A(waypoints_1_31_Din_A), .waypoints_Dout_A(waypoints_1_31_Dout_A));

endmodule