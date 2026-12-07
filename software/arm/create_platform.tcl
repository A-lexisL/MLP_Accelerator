# Run with XSCT 2022.1: xsct create_platform.tcl P0 /path/design.xsa /path/workspace
if {$argc != 3} {
    error "Expected variant, XSA path, and Vitis workspace directory"
}
set variant [lindex $argv 0]
if {$variant ni {P0 P1A P2A}} {
    error "Expected P0, P1A, or P2A"
}
set xsa [file normalize [lindex $argv 1]]
set workspace [file normalize [lindex $argv 2]]
set suffix [string tolower $variant]
set platform_name mlp_${suffix}_platform

setws $workspace
if {![file exists [file join $workspace $platform_name platform.spr]]} {
    platform create -name $platform_name -hw $xsa -no-boot-bsp
    domain create -name standalone_domain -os standalone -proc ps7_cortexa9_0
} else {
    platform read [file join $workspace $platform_name platform.spr]
}
platform active $platform_name
platform generate
puts "Generated $platform_name in $workspace"
exit
