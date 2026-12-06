# Vitis Unified IDE 2024.2 HLS component setup (no synthesis).
# Run with vitis-run from a Windows terminal.

set repo_dir [file normalize [file join [file dirname [info script]] ..]]
set workspace_dir [file normalize [file join $repo_dir .. MLP_HLS_BUILD]]

set design_files [list \
    [file join $repo_dir compute mlp.cpp] \
    [file join $repo_dir compute mlp.h] \
    [file join $repo_dir wrapper mlp_wrapper.cpp] \
    [file join $repo_dir wrapper mlp_wrapper.h]]
set testbench_files [list \
    [file join $repo_dir tests test_mlp_wrapper.cpp] \
    [file join $repo_dir tests X.inc] \
    [file join $repo_dir tests w_hid.inc] \
    [file join $repo_dir tests w_out.inc] \
    [file join $repo_dir tests labels.inc] \
    [file join $repo_dir tests sigmoid.csv]]

foreach source_file [concat $design_files $testbench_files] {
    if {![file isfile $source_file]} {
        error "Missing source file: $source_file"
    }
}
if {![file isdirectory $workspace_dir]} {
    error "Missing Vitis workspace: $workspace_dir"
}

# open_component creates its directory under the current working directory.
cd $workspace_dir
open_component mlp_baseline -flow_target vivado

foreach source_file $design_files {
    add_files $source_file
}
foreach source_file $testbench_files {
    add_files -tb $source_file
}

set_top mlp_wrapper
set_part {xc7z020-clg400-1}
create_clock -period 10 -name default
write_ini [file join $workspace_dir mlp_baseline hls_config.cfg] -filepaths absolute

# No csim_design or csynth_design: this stage only creates the component.
exit
