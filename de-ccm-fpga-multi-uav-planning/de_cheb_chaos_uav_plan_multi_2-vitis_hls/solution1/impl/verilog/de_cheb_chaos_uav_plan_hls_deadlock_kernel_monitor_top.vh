
wire kernel_monitor_reset;
wire kernel_monitor_clock;
wire kernel_monitor_report;
assign kernel_monitor_reset = ~ap_rst_n;
assign kernel_monitor_clock = ap_clk;
assign kernel_monitor_report = 1'b0;
wire [5:0] axis_block_sigs;
wire [6:0] inst_idle_sigs;
wire [0:0] inst_block_sigs;
wire kernel_block;

assign axis_block_sigs[0] = ~out_stream_TDATA_blk_n;
assign axis_block_sigs[1] = ~grp_load_environment_from_stream_fu_1343.grp_load_environment_from_stream_Pipeline_BRAM_INITIALIZATION_fu_579.init_stream_TDATA_blk_n;
assign axis_block_sigs[2] = ~grp_de_cheb_chaos_uav_plan_Pipeline_VITIS_LOOP_175_1_fu_1596.out_stream_TDATA_blk_n;
assign axis_block_sigs[3] = ~grp_de_cheb_chaos_uav_plan_Pipeline_CLEAR_STREAM_LOOP_fu_1631.out_stream_TDATA_blk_n;
assign axis_block_sigs[4] = ~grp_de_cheb_chaos_uav_plan_Pipeline_VITIS_LOOP_509_8_fu_2079.out_stream_TDATA_blk_n;
assign axis_block_sigs[5] = ~grp_stream_axilite_signals_fu_2101.out_stream_TDATA_blk_n;

assign inst_block_sigs[0] = 1'b0;

assign inst_idle_sigs[0] = 1'b0;
assign inst_idle_sigs[1] = grp_load_environment_from_stream_fu_1343.ap_idle;
assign inst_idle_sigs[2] = grp_load_environment_from_stream_fu_1343.grp_load_environment_from_stream_Pipeline_BRAM_INITIALIZATION_fu_579.ap_idle;
assign inst_idle_sigs[3] = grp_de_cheb_chaos_uav_plan_Pipeline_VITIS_LOOP_175_1_fu_1596.ap_idle;
assign inst_idle_sigs[4] = grp_de_cheb_chaos_uav_plan_Pipeline_CLEAR_STREAM_LOOP_fu_1631.ap_idle;
assign inst_idle_sigs[5] = grp_de_cheb_chaos_uav_plan_Pipeline_VITIS_LOOP_509_8_fu_2079.ap_idle;
assign inst_idle_sigs[6] = grp_stream_axilite_signals_fu_2101.ap_idle;

de_cheb_chaos_uav_plan_hls_deadlock_idx0_monitor de_cheb_chaos_uav_plan_hls_deadlock_idx0_monitor_U (
    .clock(kernel_monitor_clock),
    .reset(kernel_monitor_reset),
    .axis_block_sigs(axis_block_sigs),
    .inst_idle_sigs(inst_idle_sigs),
    .inst_block_sigs(inst_block_sigs),
    .block(kernel_block)
);


always @ (kernel_block or kernel_monitor_reset) begin
    if (kernel_block == 1'b1 && kernel_monitor_reset == 1'b0) begin
        find_kernel_block = 1'b1;
    end
    else begin
        find_kernel_block = 1'b0;
    end
end
