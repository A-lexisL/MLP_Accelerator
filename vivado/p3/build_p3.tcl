# Vivado 2024.2, Digilent board files and Python 3 on PATH
if {$argc != 1} {error "Pass a fresh project directory outside the repository"}
set here [file dirname [file normalize [info script]]]
set root [file normalize [file join $here ../..]]
set work [file normalize [lindex $argv 0]]
if {[file exists $work] || [string first [string tolower "$root/"] [string tolower "$work/"]] == 0} {
    error "Choose a new directory outside the checkout"
}
set archive [file join $root experiments P3_chunk_sweep chunk_16 "IP package" vivado_user_ip.zip]
set repo [file join $work ip_repo]
create_project new $work -part xc7z020clg400-1
set_property board_part digilentinc.com:arty-z7-20:part0:1.1 [current_project]
exec python -m zipfile -e $archive $repo
set_property ip_repo_paths [list $repo] [current_project]
update_ip_catalog
source [file join $here p3_system.tcl]
generate_target all [get_files design_1.bd]
add_files -norecurse [make_wrapper -files [get_files design_1.bd] -top]
set_property top design_1_wrapper [current_fileset]
update_compile_order -fileset sources_1
launch_runs synth_1
wait_on_run synth_1
if {[get_property PROGRESS [get_runs synth_1]] ne "100%"} {error "Synthesis failed"}
launch_runs impl_1 -to_step write_bitstream
wait_on_run impl_1
if {[get_property PROGRESS [get_runs impl_1]] ne "100%"} {error "Implementation failed"}
open_run impl_1
report_timing_summary -file [file join $work timing_summary.rpt]
write_hw_platform -fixed -include_bit -file [file join $work MLP_PingPong_ArtyZ7.xsa]
