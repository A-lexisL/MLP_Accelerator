# Batch use: vivado -mode batch -source collect_project_reports.tcl -tclargs P0 /path/to/project.xpr
if {$argc != 2} {
    error "Expected variant and Vivado project path"
}
set variant [lindex $argv 0]
set project_path [file normalize [lindex $argv 1]]
open_project -read_only $project_path
source [file join [file dirname [info script]] export_reports.tcl]
mlp_export_reports $variant synth
mlp_export_reports $variant impl
close_project
exit
