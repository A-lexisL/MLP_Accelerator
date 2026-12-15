# Restore the tested BD in the fresh project created by build_p3.tcl.
set src [file dirname [file normalize [info script]]]
set work [get_property DIRECTORY [current_project]]
set bd [file join $work new.srcs sources_1 bd design_1 design_1.bd]
file mkdir [file dirname $bd]
file copy [file join $src design_1.bd] $bd
add_files -norecurse $bd
open_bd_design $bd
validate_bd_design
save_bd_design
write_bd_tcl [file join $work exported_p3_system.tcl]
