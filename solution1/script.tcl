############################################################
## This file is generated automatically by Vitis HLS.
## Please DO NOT edit it.
## Copyright 1986-2022 Xilinx, Inc. All Rights Reserved.
############################################################
open_project mlp
set_top mlp_wrapper
add_files mlp/compute/mlp.cpp
add_files mlp/compute/mlp.h
add_files mlp/wrapper/mlp_wrapper.cpp
add_files mlp/wrapper/mlp_wrapper.h
add_files -tb mlp/tests/test_mlp_wrapper.cpp -cflags "-Wno-unknown-pragmas" -csimflags "-Wno-unknown-pragmas"
open_solution "solution1" -flow_target vivado
set_part {xc7z020-clg400-1}
create_clock -period 10 -name default
#source "./mlp/solution1/directives.tcl"
csim_design
csynth_design
cosim_design
export_design -format ip_catalog
