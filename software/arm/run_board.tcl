# Run one prepared application on the single attached Zynq Cortex-A9 target.
if {$argc != 1 || [lindex $argv 0] ni {P0 P1A P2A}} {
    error "Expected P0, P1A, or P2A"
}
set variant [lindex $argv 0]
set repo [file normalize [file join [file dirname [info script]] .. ..]]
set root [file dirname $repo]
set hardware [file join $root hardware $variant]
set name mlp_[string tolower $variant]
set elf [file join $root software_builds $variant ${name}_benchmark.elf]
connect
set cores [targets -nocase -filter {name =~ "ARM*#0"} -target-properties]
if {[llength $cores] != 1} {
    error "Expected exactly one attached Cortex-A9 core 0"
}
targets -set -nocase -filter {name =~ "ARM*#0"}
if {[state] eq "Running"} { stop }
rst -system
after 1000
targets -set -nocase -filter {name =~ "ARM*#0"}
if {[state] eq "Running"} { stop }
fpga -file [file join $hardware design_1_wrapper.bit]
loadhw -hw [file join $hardware ${name}.xsa]
source [file join $hardware ps7_init.tcl]
ps7_init
ps7_post_config
dow $elf
# Global timer: enable, prescaler zero; timer ticks remain CPU clock / 2.
mwr 0xF8F00208 0x00000001
# This BSP calls fini immediately after main; capture r0 before fini clobbers it.
set completion_breakpoint [bpadd -addr &__libc_fini_array]
con -block -timeout 30
scan [dict get [rrd -nvlist r0] r0] %x return_code
puts "APPLICATION_RETURN=$return_code"
bpremove $completion_breakpoint
disconnect
if {$return_code != 0} {
    error "Application returned failure: $return_code"
}
exit
