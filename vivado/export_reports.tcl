# Load in the Vivado Tcl Console, then call: mlp_export_reports P0 synth
# Supported stages: synth, impl. This script does not launch or reset runs.
set mlp_report_root [file normalize [file join [file dirname [info script]] .. experiments board_validation]]

proc mlp_export_reports {variant stage} {
    global mlp_report_root
    if {$variant ni {P0 P1A P2A}} {
        error "Expected variant P0, P1A, or P2A"
    }
    if {$stage ni {synth impl}} {
        error "Expected stage synth or impl"
    }
    set run_name [expr {$stage eq "synth" ? "synth_1" : "impl_1"}]
    set run [get_runs -quiet $run_name]
    if {[llength $run] != 1} {
        error "Run $run_name was not found in the open project"
    }
    set status [get_property STATUS $run]
    set complete [expr {$stage eq "synth" ?
        [string match "*synth_design Complete*" $status] :
        ([string match "*route_design Complete*" $status] ||
         [string match "*write_bitstream Complete*" $status])}]
    if {!$complete || [get_property NEEDS_REFRESH $run]} {
        error "Complete the current $run_name before exporting reports (status: $status)"
    }

    open_run $run_name
    set directory [file join $mlp_report_root $variant $stage]
    file mkdir $directory
    report_utilization -file [file join $directory utilization.rpt]
    report_utilization -hierarchical -file [file join $directory utilization_hierarchical.rpt]
    report_timing_summary -delay_type min_max -report_unconstrained -max_paths 10 \
        -file [file join $directory timing_summary.rpt]
    if {$stage eq "impl"} {
        report_drc -file [file join $directory drc.rpt]
        report_route_status -file [file join $directory route_status.rpt]
    }
    puts "Reports saved to $directory"
}
