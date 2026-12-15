# Batch use: vivado -mode batch -source export_hardware.tcl -tclargs /path/project.xpr /path/output
if {$argc != 2} {
    error "Expected Vivado project path and hardware output directory"
}
set project_path [file normalize [lindex $argv 0]]
set output_dir [file normalize [lindex $argv 1]]
open_project -read_only $project_path
set run [get_runs impl_1]
set status [get_property STATUS $run]
if {![string match "*route_design Complete*" $status] &&
    ![string match "*write_bitstream Complete*" $status]} {
    error "Implementation must finish routing before hardware export: $status"
}
if {[get_property NEEDS_REFRESH $run]} {
    error "Implementation is out of date"
}
open_run impl_1
file mkdir $output_dir
set top [get_property TOP [get_filesets sources_1]]
set bit_path [file join [get_property DIRECTORY $run] ${top}.bit]
write_bitstream -force $bit_path
file copy -force $bit_path [file join $output_dir ${top}.bit]
write_hw_platform -fixed -include_bit -force [file join $output_dir [get_property NAME [current_project]].xsa]
close_project
exit
