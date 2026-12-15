# Batch use: vivado -mode batch -source build_variant.tcl -tclargs P0
# Create the retained PS/AXI system with one selected packaged IP.
if {$argc != 1 || [lindex $argv 0] ni {P0 P1A P2A}} {
    error "Expected variant P0, P1A, or P2A"
}
set variant [lindex $argv 0]
set script_dir [file dirname [file normalize [info script]]]
set repo [file normalize [file join $script_dir ..]]
set work_root [file dirname $repo]
set project_name mlp_[string tolower $variant]
set project_dir [file join $work_root vivado_runs $project_name]
set project_file [file join $project_dir ${project_name}.xpr]
set ip_repo [file join $work_root ip_repo $variant]
set hardware_dir [file join $work_root hardware $variant]
if {![file isfile [file join $ip_repo component.xml]]} {
    error "Extract the selected IP ZIP into $ip_repo before building"
}
source [file join $script_dir export_reports.tcl]
# Preserve the archived experiment reports when reproducing the design.
set mlp_report_root [file join $work_root reproduced_reports]

if {![file exists $project_file]} {
    create_project $project_name $project_dir -part xc7z020clg400-1
    set_property BOARD_PART digilentinc.com:arty-z7-20:part0:1.1 [current_project]
    set_property TARGET_LANGUAGE Verilog [current_project]
    set_property IP_REPO_PATHS [list $ip_repo] [current_project]
    update_ip_catalog
    source [file join $script_dir p0_system.tcl]
    validate_bd_design
    save_bd_design
    generate_target all [get_files design_1.bd]
    set wrappers [make_wrapper -files [get_files design_1.bd] -top]
    add_files -norecurse $wrappers
    set_property TOP design_1_wrapper [get_filesets sources_1]
    update_compile_order -fileset sources_1
    create_ip_run [get_files design_1.bd]
    set_property STRATEGY {Vivado Synthesis Defaults} [get_runs synth_1]
    set_property STRATEGY {Vivado Implementation Defaults} [get_runs impl_1]
} else {
    open_project $project_file
    if {[get_property IP_REPO_PATHS [current_project]] ne $ip_repo} {
        error "Unexpected IP repository in $project_file"
    }
}

if {[get_property PROGRESS [get_runs synth_1]] ne "100%"} {
    launch_runs synth_1 -jobs 2
    wait_on_run synth_1
}
mlp_export_reports $variant synth
close_design

set status [get_property STATUS [get_runs impl_1]]
if {![string match "*write_bitstream Complete*" $status]} {
    launch_runs impl_1 -to_step write_bitstream -jobs 2
    wait_on_run impl_1
}
mlp_export_reports $variant impl
file mkdir $hardware_dir
file copy -force [file join [get_property DIRECTORY [get_runs impl_1]] design_1_wrapper.bit] \
    [file join $hardware_dir design_1_wrapper.bit]
write_hw_platform -fixed -include_bit -force [file join $hardware_dir ${project_name}.xsa]
close_project
puts "Completed $variant: project, synthesis, implementation, bitstream, XSA and reports"
exit
