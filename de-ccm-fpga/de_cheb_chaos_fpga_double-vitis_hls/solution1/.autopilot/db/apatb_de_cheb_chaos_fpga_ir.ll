; ModuleID = '/home/amos/sw_comparables/hls/de_cheb_chaos_fpga_double-vitis_hls/solution1/.autopilot/db/a.g.ld.5.gdce.bc'
source_filename = "llvm-link"
target datalayout = "e-m:e-i64:64-i128:128-i256:256-i512:512-i1024:1024-i2048:2048-i4096:4096-n8:16:32:64-S128-v16:16-v24:32-v32:32-v48:64-v96:128-v192:256-v256:256-v512:512-v1024:1024"
target triple = "fpga64-xilinx-none"

%"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>" = type { %"struct.hls::axis<ap_uint<64>, 0, 0, 0, '8', false>" }
%"struct.hls::axis<ap_uint<64>, 0, 0, 0, '8', false>" = type { %"struct.ap_uint<64>", %"struct.ap_uint<8>", %"struct.ap_uint<8>", %"struct.ssdm_int<8, false>", %"struct.ap_uint<1>", %"struct.ssdm_int<8, false>", %"struct.ssdm_int<8, false>" }
%"struct.ap_uint<64>" = type { %"struct.ap_int_base<64, false>" }
%"struct.ap_int_base<64, false>" = type { %"struct.ssdm_int<64, false>" }
%"struct.ssdm_int<64, false>" = type { i64 }
%"struct.ap_uint<8>" = type { %"struct.ap_int_base<8, false>" }
%"struct.ap_int_base<8, false>" = type { %"struct.ssdm_int<8, false>" }
%"struct.ap_uint<1>" = type { %"struct.ap_int_base<1, false>" }
%"struct.ap_int_base<1, false>" = type { %"struct.ssdm_int<1, false>" }
%"struct.ssdm_int<1, false>" = type { i1 }
%"struct.ssdm_int<8, false>" = type { i8 }

; Function Attrs: noinline
define void @apatb_de_cheb_chaos_fpga_ir(%"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* noalias nonnull dereferenceable(16) %out_stream, float* noalias nonnull "fpga.decayed.dim.hint"="3000" %parent_pop, float* noalias nonnull "fpga.decayed.dim.hint"="3000" %mutant_pop, float* noalias nonnull "fpga.decayed.dim.hint"="3000" %trial_pop, float* noalias nonnull "fpga.decayed.dim.hint"="100" %parent_cost, float* noalias nonnull "fpga.decayed.dim.hint"="100" %trial_cost, float* noalias nocapture nonnull readonly "fpga.decayed.dim.hint"="30" %lb, float* noalias nocapture nonnull readonly "fpga.decayed.dim.hint"="30" %ub, double* noalias nonnull "fpga.decayed.dim.hint"="1024" %chaos_seq, i32 %num_dimensions, i32 %population_size, i32 %max_generations, i32 %words_per_pkt, i32 %run_seed, i32 %func_id, float %beta_min, float %beta_max, float %pCR) local_unnamed_addr #0 {
entry:
  %out_stream_copy.data = alloca i64, align 512
  %out_stream_copy.keep = alloca i8, align 512
  %out_stream_copy.strb = alloca i8, align 512
  %out_stream_copy.last = alloca i1, align 512
  %0 = bitcast float* %parent_pop to [3000 x float]*
  %1 = call i8* @malloc(i64 12000)
  %parent_pop_copy = bitcast i8* %1 to [3000 x float]*
  %2 = bitcast float* %mutant_pop to [3000 x float]*
  %3 = call i8* @malloc(i64 12000)
  %mutant_pop_copy = bitcast i8* %3 to [3000 x float]*
  %4 = bitcast float* %trial_pop to [3000 x float]*
  %5 = call i8* @malloc(i64 12000)
  %trial_pop_copy = bitcast i8* %5 to [3000 x float]*
  %6 = bitcast float* %parent_cost to [100 x float]*
  %parent_cost_copy = alloca [100 x float], align 512
  %7 = bitcast float* %trial_cost to [100 x float]*
  %trial_cost_copy = alloca [100 x float], align 512
  %8 = bitcast float* %lb to [30 x float]*
  %lb_copy = alloca [30 x float], align 512
  %9 = bitcast float* %ub to [30 x float]*
  %ub_copy = alloca [30 x float], align 512
  %10 = bitcast double* %chaos_seq to [1024 x double]*
  %11 = call i8* @malloc(i64 8192)
  %chaos_seq_copy = bitcast i8* %11 to [1024 x double]*
  call fastcc void @copy_in(%"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* nonnull %out_stream, i64* nonnull align 512 %out_stream_copy.data, i8* nonnull align 512 %out_stream_copy.keep, i8* nonnull align 512 %out_stream_copy.strb, i1* nonnull align 512 %out_stream_copy.last, [3000 x float]* nonnull %0, [3000 x float]* %parent_pop_copy, [3000 x float]* nonnull %2, [3000 x float]* %mutant_pop_copy, [3000 x float]* nonnull %4, [3000 x float]* %trial_pop_copy, [100 x float]* nonnull %6, [100 x float]* nonnull align 512 %parent_cost_copy, [100 x float]* nonnull %7, [100 x float]* nonnull align 512 %trial_cost_copy, [30 x float]* nonnull %8, [30 x float]* nonnull align 512 %lb_copy, [30 x float]* nonnull %9, [30 x float]* nonnull align 512 %ub_copy, [1024 x double]* nonnull %10, [1024 x double]* %chaos_seq_copy)
  call void @apatb_de_cheb_chaos_fpga_hw(i64* %out_stream_copy.data, i8* %out_stream_copy.keep, i8* %out_stream_copy.strb, i1* %out_stream_copy.last, [3000 x float]* %parent_pop_copy, [3000 x float]* %mutant_pop_copy, [3000 x float]* %trial_pop_copy, [100 x float]* %parent_cost_copy, [100 x float]* %trial_cost_copy, [30 x float]* %lb_copy, [30 x float]* %ub_copy, [1024 x double]* %chaos_seq_copy, i32 %num_dimensions, i32 %population_size, i32 %max_generations, i32 %words_per_pkt, i32 %run_seed, i32 %func_id, float %beta_min, float %beta_max, float %pCR)
  call void @copy_back(%"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* %out_stream, i64* %out_stream_copy.data, i8* %out_stream_copy.keep, i8* %out_stream_copy.strb, i1* %out_stream_copy.last, [3000 x float]* %0, [3000 x float]* %parent_pop_copy, [3000 x float]* %2, [3000 x float]* %mutant_pop_copy, [3000 x float]* %4, [3000 x float]* %trial_pop_copy, [100 x float]* %6, [100 x float]* %parent_cost_copy, [100 x float]* %7, [100 x float]* %trial_cost_copy, [30 x float]* %8, [30 x float]* %lb_copy, [30 x float]* %9, [30 x float]* %ub_copy, [1024 x double]* %10, [1024 x double]* %chaos_seq_copy)
  tail call void @free(i8* %1)
  tail call void @free(i8* %3)
  tail call void @free(i8* %5)
  tail call void @free(i8* %11)
  ret void
}

; Function Attrs: argmemonly noinline willreturn
define internal fastcc void @copy_in(%"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"*, i64* align 512 "unpacked"="1.0" %_V_data_V, i8* align 512 "unpacked"="1.1" %_V_keep_V, i8* align 512 "unpacked"="1.2" %_V_strb_V, i1* align 512 "unpacked"="1.3" %_V_last_V, [3000 x float]* readonly, [3000 x float]*, [3000 x float]* readonly, [3000 x float]*, [3000 x float]* readonly, [3000 x float]*, [100 x float]* readonly, [100 x float]* align 512, [100 x float]* readonly, [100 x float]* align 512, [30 x float]* readonly, [30 x float]* align 512, [30 x float]* readonly, [30 x float]* align 512, [1024 x double]* readonly, [1024 x double]*) unnamed_addr #1 {
entry:
  call fastcc void @"onebyonecpy_hls.p0class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"(i64* align 512 %_V_data_V, i8* align 512 %_V_keep_V, i8* align 512 %_V_strb_V, i1* align 512 %_V_last_V, %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* %0)
  call fastcc void @onebyonecpy_hls.p0a3000f32([3000 x float]* %2, [3000 x float]* %1)
  call fastcc void @onebyonecpy_hls.p0a3000f32([3000 x float]* %4, [3000 x float]* %3)
  call fastcc void @onebyonecpy_hls.p0a3000f32([3000 x float]* %6, [3000 x float]* %5)
  call fastcc void @onebyonecpy_hls.p0a100f32([100 x float]* align 512 %8, [100 x float]* %7)
  call fastcc void @onebyonecpy_hls.p0a100f32([100 x float]* align 512 %10, [100 x float]* %9)
  call fastcc void @onebyonecpy_hls.p0a30f32([30 x float]* align 512 %12, [30 x float]* %11)
  call fastcc void @onebyonecpy_hls.p0a30f32([30 x float]* align 512 %14, [30 x float]* %13)
  call fastcc void @onebyonecpy_hls.p0a1024f64([1024 x double]* %16, [1024 x double]* %15)
  ret void
}

; Function Attrs: argmemonly noinline willreturn
define internal fastcc void @"onebyonecpy_hls.p0class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"(i64* align 512 "unpacked"="0.0" %dst_V_data_V, i8* align 512 "unpacked"="0.1" %dst_V_keep_V, i8* align 512 "unpacked"="0.2" %dst_V_strb_V, i1* align 512 "unpacked"="0.3" %dst_V_last_V, %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* %src) unnamed_addr #2 {
entry:
  %0 = icmp eq %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* %src, null
  br i1 %0, label %ret, label %copy

copy:                                             ; preds = %entry
  call fastcc void @"streamcpy_hls.p0class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"(i64* align 512 %dst_V_data_V, i8* align 512 %dst_V_keep_V, i8* align 512 %dst_V_strb_V, i1* align 512 %dst_V_last_V, %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* nonnull %src)
  br label %ret

ret:                                              ; preds = %copy, %entry
  ret void
}

; Function Attrs: argmemonly noinline willreturn
define internal fastcc void @"streamcpy_hls.p0class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"(i64* nocapture align 512 "unpacked"="0.0" %_V_data_V, i8* nocapture align 512 "unpacked"="0.1" %_V_keep_V, i8* nocapture align 512 "unpacked"="0.2" %_V_strb_V, i1* nocapture align 512 "unpacked"="0.3" %_V_last_V, %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* nocapture) unnamed_addr #3 {
entry:
  %1 = alloca %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"
  %2 = alloca i64
  %3 = alloca i8
  %4 = alloca i8
  %5 = alloca i1
  br label %empty

empty:                                            ; preds = %push, %entry
  %6 = bitcast %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* %0 to i8*
  %7 = call i1 @fpga_fifo_not_empty_16(i8* %6)
  br i1 %7, label %push, label %ret

push:                                             ; preds = %empty
  %8 = bitcast %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* %1 to i8*
  %9 = bitcast %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* %0 to i8*
  call void @fpga_fifo_pop_16(i8* %8, i8* %9)
  %10 = load volatile %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>", %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* %1
  %.fca.0.0.0.0.0.extract = extractvalue %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>" %10, 0, 0, 0, 0, 0
  %.fca.0.1.0.0.0.extract = extractvalue %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>" %10, 0, 1, 0, 0, 0
  %.fca.0.2.0.0.0.extract = extractvalue %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>" %10, 0, 2, 0, 0, 0
  %.fca.0.4.0.0.0.extract = extractvalue %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>" %10, 0, 4, 0, 0, 0
  store i64 %.fca.0.0.0.0.0.extract, i64* %2
  %11 = bitcast i64* %2 to i8*
  %12 = bitcast i64* %_V_data_V to i8*
  call void @fpga_fifo_push_8(i8* %11, i8* %12)
  store i8 %.fca.0.1.0.0.0.extract, i8* %4
  call void @fpga_fifo_push_1(i8* %4, i8* %_V_keep_V)
  store i8 %.fca.0.2.0.0.0.extract, i8* %3
  call void @fpga_fifo_push_1(i8* %3, i8* %_V_strb_V)
  store i1 %.fca.0.4.0.0.0.extract, i1* %5
  %13 = bitcast i1* %5 to i8*
  %14 = bitcast i1* %_V_last_V to i8*
  call void @fpga_fifo_push_1(i8* %13, i8* %14)
  br label %empty, !llvm.loop !5

ret:                                              ; preds = %empty
  ret void
}

; Function Attrs: argmemonly noinline norecurse willreturn
define internal fastcc void @onebyonecpy_hls.p0a3000f32([3000 x float]* %dst, [3000 x float]* readonly %src) unnamed_addr #4 {
entry:
  %0 = icmp eq [3000 x float]* %dst, null
  %1 = icmp eq [3000 x float]* %src, null
  %2 = or i1 %0, %1
  br i1 %2, label %ret, label %copy

copy:                                             ; preds = %entry
  call void @arraycpy_hls.p0a3000f32([3000 x float]* nonnull %dst, [3000 x float]* nonnull %src, i64 3000)
  br label %ret

ret:                                              ; preds = %copy, %entry
  ret void
}

; Function Attrs: argmemonly noinline norecurse willreturn
define void @arraycpy_hls.p0a3000f32([3000 x float]* %dst, [3000 x float]* readonly %src, i64 %num) local_unnamed_addr #5 {
entry:
  %0 = icmp eq [3000 x float]* %src, null
  %1 = icmp eq [3000 x float]* %dst, null
  %2 = or i1 %1, %0
  br i1 %2, label %ret, label %copy

copy:                                             ; preds = %entry
  %for.loop.cond1 = icmp sgt i64 %num, 0
  br i1 %for.loop.cond1, label %for.loop.lr.ph, label %copy.split

for.loop.lr.ph:                                   ; preds = %copy
  br label %for.loop

for.loop:                                         ; preds = %for.loop, %for.loop.lr.ph
  %for.loop.idx2 = phi i64 [ 0, %for.loop.lr.ph ], [ %for.loop.idx.next, %for.loop ]
  %dst.addr = getelementptr [3000 x float], [3000 x float]* %dst, i64 0, i64 %for.loop.idx2
  %src.addr = getelementptr [3000 x float], [3000 x float]* %src, i64 0, i64 %for.loop.idx2
  %3 = load float, float* %src.addr, align 4
  store float %3, float* %dst.addr, align 4
  %for.loop.idx.next = add nuw nsw i64 %for.loop.idx2, 1
  %exitcond = icmp ne i64 %for.loop.idx.next, %num
  br i1 %exitcond, label %for.loop, label %copy.split

copy.split:                                       ; preds = %for.loop, %copy
  br label %ret

ret:                                              ; preds = %copy.split, %entry
  ret void
}

; Function Attrs: argmemonly noinline norecurse willreturn
define internal fastcc void @onebyonecpy_hls.p0a100f32([100 x float]* align 512 %dst, [100 x float]* readonly %src) unnamed_addr #4 {
entry:
  %0 = icmp eq [100 x float]* %dst, null
  %1 = icmp eq [100 x float]* %src, null
  %2 = or i1 %0, %1
  br i1 %2, label %ret, label %copy

copy:                                             ; preds = %entry
  call void @arraycpy_hls.p0a100f32([100 x float]* nonnull %dst, [100 x float]* nonnull %src, i64 100)
  br label %ret

ret:                                              ; preds = %copy, %entry
  ret void
}

; Function Attrs: argmemonly noinline norecurse willreturn
define void @arraycpy_hls.p0a100f32([100 x float]* %dst, [100 x float]* readonly %src, i64 %num) local_unnamed_addr #5 {
entry:
  %0 = icmp eq [100 x float]* %src, null
  %1 = icmp eq [100 x float]* %dst, null
  %2 = or i1 %1, %0
  br i1 %2, label %ret, label %copy

copy:                                             ; preds = %entry
  %for.loop.cond1 = icmp sgt i64 %num, 0
  br i1 %for.loop.cond1, label %for.loop.lr.ph, label %copy.split

for.loop.lr.ph:                                   ; preds = %copy
  br label %for.loop

for.loop:                                         ; preds = %for.loop, %for.loop.lr.ph
  %for.loop.idx2 = phi i64 [ 0, %for.loop.lr.ph ], [ %for.loop.idx.next, %for.loop ]
  %dst.addr = getelementptr [100 x float], [100 x float]* %dst, i64 0, i64 %for.loop.idx2
  %src.addr = getelementptr [100 x float], [100 x float]* %src, i64 0, i64 %for.loop.idx2
  %3 = load float, float* %src.addr, align 4
  store float %3, float* %dst.addr, align 4
  %for.loop.idx.next = add nuw nsw i64 %for.loop.idx2, 1
  %exitcond = icmp ne i64 %for.loop.idx.next, %num
  br i1 %exitcond, label %for.loop, label %copy.split

copy.split:                                       ; preds = %for.loop, %copy
  br label %ret

ret:                                              ; preds = %copy.split, %entry
  ret void
}

; Function Attrs: argmemonly noinline norecurse willreturn
define internal fastcc void @onebyonecpy_hls.p0a30f32([30 x float]* align 512 %dst, [30 x float]* readonly %src) unnamed_addr #4 {
entry:
  %0 = icmp eq [30 x float]* %dst, null
  %1 = icmp eq [30 x float]* %src, null
  %2 = or i1 %0, %1
  br i1 %2, label %ret, label %copy

copy:                                             ; preds = %entry
  call void @arraycpy_hls.p0a30f32([30 x float]* nonnull %dst, [30 x float]* nonnull %src, i64 30)
  br label %ret

ret:                                              ; preds = %copy, %entry
  ret void
}

; Function Attrs: argmemonly noinline norecurse willreturn
define void @arraycpy_hls.p0a30f32([30 x float]* %dst, [30 x float]* readonly %src, i64 %num) local_unnamed_addr #5 {
entry:
  %0 = icmp eq [30 x float]* %src, null
  %1 = icmp eq [30 x float]* %dst, null
  %2 = or i1 %1, %0
  br i1 %2, label %ret, label %copy

copy:                                             ; preds = %entry
  %for.loop.cond1 = icmp sgt i64 %num, 0
  br i1 %for.loop.cond1, label %for.loop.lr.ph, label %copy.split

for.loop.lr.ph:                                   ; preds = %copy
  br label %for.loop

for.loop:                                         ; preds = %for.loop, %for.loop.lr.ph
  %for.loop.idx2 = phi i64 [ 0, %for.loop.lr.ph ], [ %for.loop.idx.next, %for.loop ]
  %dst.addr = getelementptr [30 x float], [30 x float]* %dst, i64 0, i64 %for.loop.idx2
  %src.addr = getelementptr [30 x float], [30 x float]* %src, i64 0, i64 %for.loop.idx2
  %3 = load float, float* %src.addr, align 4
  store float %3, float* %dst.addr, align 4
  %for.loop.idx.next = add nuw nsw i64 %for.loop.idx2, 1
  %exitcond = icmp ne i64 %for.loop.idx.next, %num
  br i1 %exitcond, label %for.loop, label %copy.split

copy.split:                                       ; preds = %for.loop, %copy
  br label %ret

ret:                                              ; preds = %copy.split, %entry
  ret void
}

; Function Attrs: argmemonly noinline norecurse willreturn
define internal fastcc void @onebyonecpy_hls.p0a1024f64([1024 x double]* %dst, [1024 x double]* readonly %src) unnamed_addr #4 {
entry:
  %0 = icmp eq [1024 x double]* %dst, null
  %1 = icmp eq [1024 x double]* %src, null
  %2 = or i1 %0, %1
  br i1 %2, label %ret, label %copy

copy:                                             ; preds = %entry
  call void @arraycpy_hls.p0a1024f64([1024 x double]* nonnull %dst, [1024 x double]* nonnull %src, i64 1024)
  br label %ret

ret:                                              ; preds = %copy, %entry
  ret void
}

; Function Attrs: argmemonly noinline norecurse willreturn
define void @arraycpy_hls.p0a1024f64([1024 x double]* %dst, [1024 x double]* readonly %src, i64 %num) local_unnamed_addr #5 {
entry:
  %0 = icmp eq [1024 x double]* %src, null
  %1 = icmp eq [1024 x double]* %dst, null
  %2 = or i1 %1, %0
  br i1 %2, label %ret, label %copy

copy:                                             ; preds = %entry
  %for.loop.cond1 = icmp sgt i64 %num, 0
  br i1 %for.loop.cond1, label %for.loop.lr.ph, label %copy.split

for.loop.lr.ph:                                   ; preds = %copy
  br label %for.loop

for.loop:                                         ; preds = %for.loop, %for.loop.lr.ph
  %for.loop.idx2 = phi i64 [ 0, %for.loop.lr.ph ], [ %for.loop.idx.next, %for.loop ]
  %dst.addr = getelementptr [1024 x double], [1024 x double]* %dst, i64 0, i64 %for.loop.idx2
  %src.addr = getelementptr [1024 x double], [1024 x double]* %src, i64 0, i64 %for.loop.idx2
  %3 = load double, double* %src.addr, align 8
  store double %3, double* %dst.addr, align 8
  %for.loop.idx.next = add nuw nsw i64 %for.loop.idx2, 1
  %exitcond = icmp ne i64 %for.loop.idx.next, %num
  br i1 %exitcond, label %for.loop, label %copy.split

copy.split:                                       ; preds = %for.loop, %copy
  br label %ret

ret:                                              ; preds = %copy.split, %entry
  ret void
}

; Function Attrs: argmemonly noinline willreturn
define internal fastcc void @copy_out(%"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"*, i64* align 512 "unpacked"="1.0" %_V_data_V, i8* align 512 "unpacked"="1.1" %_V_keep_V, i8* align 512 "unpacked"="1.2" %_V_strb_V, i1* align 512 "unpacked"="1.3" %_V_last_V, [3000 x float]*, [3000 x float]* readonly, [3000 x float]*, [3000 x float]* readonly, [3000 x float]*, [3000 x float]* readonly, [100 x float]*, [100 x float]* readonly align 512, [100 x float]*, [100 x float]* readonly align 512, [30 x float]*, [30 x float]* readonly align 512, [30 x float]*, [30 x float]* readonly align 512, [1024 x double]*, [1024 x double]* readonly) unnamed_addr #6 {
entry:
  call fastcc void @"onebyonecpy_hls.p0class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>.224"(%"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* %0, i64* align 512 %_V_data_V, i8* align 512 %_V_keep_V, i8* align 512 %_V_strb_V, i1* align 512 %_V_last_V)
  call fastcc void @onebyonecpy_hls.p0a3000f32([3000 x float]* %1, [3000 x float]* %2)
  call fastcc void @onebyonecpy_hls.p0a3000f32([3000 x float]* %3, [3000 x float]* %4)
  call fastcc void @onebyonecpy_hls.p0a3000f32([3000 x float]* %5, [3000 x float]* %6)
  call fastcc void @onebyonecpy_hls.p0a100f32([100 x float]* %7, [100 x float]* align 512 %8)
  call fastcc void @onebyonecpy_hls.p0a100f32([100 x float]* %9, [100 x float]* align 512 %10)
  call fastcc void @onebyonecpy_hls.p0a30f32([30 x float]* %11, [30 x float]* align 512 %12)
  call fastcc void @onebyonecpy_hls.p0a30f32([30 x float]* %13, [30 x float]* align 512 %14)
  call fastcc void @onebyonecpy_hls.p0a1024f64([1024 x double]* %15, [1024 x double]* %16)
  ret void
}

declare i8* @malloc(i64) local_unnamed_addr

declare void @free(i8*) local_unnamed_addr

; Function Attrs: argmemonly noinline willreturn
define internal fastcc void @"onebyonecpy_hls.p0class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>.224"(%"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* %dst, i64* align 512 "unpacked"="1.0" %src_V_data_V, i8* align 512 "unpacked"="1.1" %src_V_keep_V, i8* align 512 "unpacked"="1.2" %src_V_strb_V, i1* align 512 "unpacked"="1.3" %src_V_last_V) unnamed_addr #2 {
entry:
  %0 = icmp eq %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* %dst, null
  br i1 %0, label %ret, label %copy

copy:                                             ; preds = %entry
  call fastcc void @"streamcpy_hls.p0class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>.227"(%"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* nonnull %dst, i64* align 512 %src_V_data_V, i8* align 512 %src_V_keep_V, i8* align 512 %src_V_strb_V, i1* align 512 %src_V_last_V)
  br label %ret

ret:                                              ; preds = %copy, %entry
  ret void
}

; Function Attrs: argmemonly noinline willreturn
define internal fastcc void @"streamcpy_hls.p0class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>.227"(%"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* nocapture, i64* nocapture align 512 "unpacked"="1.0" %_V_data_V, i8* nocapture align 512 "unpacked"="1.1" %_V_keep_V, i8* nocapture align 512 "unpacked"="1.2" %_V_strb_V, i1* nocapture align 512 "unpacked"="1.3" %_V_last_V) unnamed_addr #3 {
entry:
  %1 = alloca i64
  %2 = alloca i8
  %3 = alloca i8
  %4 = alloca i1
  %5 = alloca %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"
  br label %empty

empty:                                            ; preds = %push, %entry
  %6 = bitcast i64* %_V_data_V to i8*
  %7 = call i1 @fpga_fifo_not_empty_8(i8* %6)
  br i1 %7, label %push, label %ret

push:                                             ; preds = %empty
  %8 = bitcast i64* %1 to i8*
  %9 = bitcast i64* %_V_data_V to i8*
  call void @fpga_fifo_pop_8(i8* %8, i8* %9)
  %10 = load volatile i64, i64* %1
  call void @fpga_fifo_pop_1(i8* %3, i8* %_V_keep_V)
  %11 = load volatile i8, i8* %3
  call void @fpga_fifo_pop_1(i8* %2, i8* %_V_strb_V)
  %12 = load volatile i8, i8* %2
  %13 = bitcast i1* %4 to i8*
  %14 = bitcast i1* %_V_last_V to i8*
  call void @fpga_fifo_pop_1(i8* %13, i8* %14)
  %15 = bitcast i1* %4 to i8*
  %16 = load i8, i8* %15
  %17 = trunc i8 %16 to i1
  %.fca.0.0.0.0.0.insert = insertvalue %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>" undef, i64 %10, 0, 0, 0, 0, 0
  %.fca.0.1.0.0.0.insert = insertvalue %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>" %.fca.0.0.0.0.0.insert, i8 %11, 0, 1, 0, 0, 0
  %.fca.0.2.0.0.0.insert = insertvalue %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>" %.fca.0.1.0.0.0.insert, i8 %12, 0, 2, 0, 0, 0
  %.fca.0.4.0.0.0.insert = insertvalue %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>" %.fca.0.2.0.0.0.insert, i1 %17, 0, 4, 0, 0, 0
  store %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>" %.fca.0.4.0.0.0.insert, %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* %5
  %18 = bitcast %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* %5 to i8*
  %19 = bitcast %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* %0 to i8*
  call void @fpga_fifo_push_16(i8* %18, i8* %19)
  br label %empty, !llvm.loop !5

ret:                                              ; preds = %empty
  ret void
}

declare void @apatb_de_cheb_chaos_fpga_hw(i64*, i8*, i8*, i1*, [3000 x float]*, [3000 x float]*, [3000 x float]*, [100 x float]*, [100 x float]*, [30 x float]*, [30 x float]*, [1024 x double]*, i32, i32, i32, i32, i32, i32, float, float, float)

; Function Attrs: argmemonly noinline willreturn
define internal fastcc void @copy_back(%"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"*, i64* align 512 "unpacked"="1.0" %_V_data_V, i8* align 512 "unpacked"="1.1" %_V_keep_V, i8* align 512 "unpacked"="1.2" %_V_strb_V, i1* align 512 "unpacked"="1.3" %_V_last_V, [3000 x float]*, [3000 x float]* readonly, [3000 x float]*, [3000 x float]* readonly, [3000 x float]*, [3000 x float]* readonly, [100 x float]*, [100 x float]* readonly align 512, [100 x float]*, [100 x float]* readonly align 512, [30 x float]*, [30 x float]* readonly align 512, [30 x float]*, [30 x float]* readonly align 512, [1024 x double]*, [1024 x double]* readonly) unnamed_addr #6 {
entry:
  call fastcc void @"onebyonecpy_hls.p0class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>.224"(%"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* %0, i64* align 512 %_V_data_V, i8* align 512 %_V_keep_V, i8* align 512 %_V_strb_V, i1* align 512 %_V_last_V)
  call fastcc void @onebyonecpy_hls.p0a3000f32([3000 x float]* %1, [3000 x float]* %2)
  call fastcc void @onebyonecpy_hls.p0a3000f32([3000 x float]* %3, [3000 x float]* %4)
  call fastcc void @onebyonecpy_hls.p0a3000f32([3000 x float]* %5, [3000 x float]* %6)
  call fastcc void @onebyonecpy_hls.p0a100f32([100 x float]* %7, [100 x float]* align 512 %8)
  call fastcc void @onebyonecpy_hls.p0a100f32([100 x float]* %9, [100 x float]* align 512 %10)
  call fastcc void @onebyonecpy_hls.p0a1024f64([1024 x double]* %15, [1024 x double]* %16)
  ret void
}

declare void @de_cheb_chaos_fpga_hw_stub(%"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* noalias nonnull, float* noalias nonnull, float* noalias nonnull, float* noalias nonnull, float* noalias nonnull, float* noalias nonnull, float* noalias nocapture nonnull readonly, float* noalias nocapture nonnull readonly, double* noalias nonnull, i32, i32, i32, i32, i32, i32, float, float, float)

define void @de_cheb_chaos_fpga_hw_stub_wrapper(i64*, i8*, i8*, i1*, [3000 x float]*, [3000 x float]*, [3000 x float]*, [100 x float]*, [100 x float]*, [30 x float]*, [30 x float]*, [1024 x double]*, i32, i32, i32, i32, i32, i32, float, float, float) #7 {
entry:
  %21 = call i8* @malloc(i64 16)
  %22 = bitcast i8* %21 to %"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"*
  call void @copy_out(%"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* %22, i64* %0, i8* %1, i8* %2, i1* %3, [3000 x float]* null, [3000 x float]* %4, [3000 x float]* null, [3000 x float]* %5, [3000 x float]* null, [3000 x float]* %6, [100 x float]* null, [100 x float]* %7, [100 x float]* null, [100 x float]* %8, [30 x float]* null, [30 x float]* %9, [30 x float]* null, [30 x float]* %10, [1024 x double]* null, [1024 x double]* %11)
  %23 = bitcast [3000 x float]* %4 to float*
  %24 = bitcast [3000 x float]* %5 to float*
  %25 = bitcast [3000 x float]* %6 to float*
  %26 = bitcast [100 x float]* %7 to float*
  %27 = bitcast [100 x float]* %8 to float*
  %28 = bitcast [30 x float]* %9 to float*
  %29 = bitcast [30 x float]* %10 to float*
  %30 = bitcast [1024 x double]* %11 to double*
  call void @de_cheb_chaos_fpga_hw_stub(%"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* %22, float* %23, float* %24, float* %25, float* %26, float* %27, float* %28, float* %29, double* %30, i32 %12, i32 %13, i32 %14, i32 %15, i32 %16, i32 %17, float %18, float %19, float %20)
  call void @copy_in(%"class.hls::stream<hls::axis<ap_uint<64>, 0, 0, 0, '8', false>, 0>"* %22, i64* %0, i8* %1, i8* %2, i1* %3, [3000 x float]* null, [3000 x float]* %4, [3000 x float]* null, [3000 x float]* %5, [3000 x float]* null, [3000 x float]* %6, [100 x float]* null, [100 x float]* %7, [100 x float]* null, [100 x float]* %8, [30 x float]* null, [30 x float]* %9, [30 x float]* null, [30 x float]* %10, [1024 x double]* null, [1024 x double]* %11)
  call void @free(i8* %21)
  ret void
}

declare i1 @fpga_fifo_not_empty_16(i8*)

declare i1 @fpga_fifo_not_empty_8(i8*)

declare void @fpga_fifo_pop_16(i8*, i8*)

declare void @fpga_fifo_pop_8(i8*, i8*)

declare void @fpga_fifo_pop_1(i8*, i8*)

declare void @fpga_fifo_push_16(i8*, i8*)

declare void @fpga_fifo_push_8(i8*, i8*)

declare void @fpga_fifo_push_1(i8*, i8*)

attributes #0 = { noinline "fpga.wrapper.func"="wrapper" }
attributes #1 = { argmemonly noinline willreturn "fpga.wrapper.func"="copyin" }
attributes #2 = { argmemonly noinline willreturn "fpga.wrapper.func"="onebyonecpy_hls" }
attributes #3 = { argmemonly noinline willreturn "fpga.wrapper.func"="streamcpy_hls" }
attributes #4 = { argmemonly noinline norecurse willreturn "fpga.wrapper.func"="onebyonecpy_hls" }
attributes #5 = { argmemonly noinline norecurse willreturn "fpga.wrapper.func"="arraycpy_hls" }
attributes #6 = { argmemonly noinline willreturn "fpga.wrapper.func"="copyout" }
attributes #7 = { "fpga.wrapper.func"="stub" }

!llvm.dbg.cu = !{}
!llvm.ident = !{!0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0, !0}
!llvm.module.flags = !{!1, !2, !3}
!blackbox_cfg = !{!4}

!0 = !{!"clang version 7.0.0 "}
!1 = !{i32 2, !"Dwarf Version", i32 4}
!2 = !{i32 2, !"Debug Info Version", i32 3}
!3 = !{i32 1, !"wchar_size", i32 4}
!4 = !{}
!5 = distinct !{!5, !6}
!6 = !{!"llvm.loop.rotate.disable"}
