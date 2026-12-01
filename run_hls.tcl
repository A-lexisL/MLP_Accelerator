# Run from any directory: vitis_hls -f /path/to/mlp/run_hls.tcl
# Optional argument: csim (default), synth, cosim, or export.
set action csim
if {$argc > 0} {
    set action [lindex $argv 0]
}
if {$action ni {csim synth cosim export}} {
    error "Expected csim, synth, cosim, or export"
}

set project_dir [file dirname [file normalize [info script]]]
open_project $project_dir
set_top mlp
add_files [file join $project_dir compute mlp.cpp]
add_files [file join $project_dir compute mlp.h]
add_files [file join $project_dir tests sigmoid.csv]
add_files -tb [file join $project_dir tests test_mlp.cpp]
foreach name {X.inc w_hid.inc w_out.inc labels.inc} {
    add_files -tb [file join $project_dir tests $name]
}
open_solution "solution1" -flow_target vivado
set_part {xc7z020clg400-1}
create_clock -period 10 -name default
csim_design
if {$action ne "csim"} {
    csynth_design
}
if {$action eq "cosim" || $action eq "export"} {
    cosim_design -rtl verilog
}
if {$action eq "export"} {
    export_design -format ip_catalog
}
exit
