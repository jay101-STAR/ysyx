# Clock-only constraint for register-to-register timing analysis.
# Yosys splitnets turns vector I/O ports into individual bit ports.
set clk_port_name clk
set CLK_FREQ_MHZ 10
if {[info exists env(CLK_FREQ_MHZ)]} {
  set CLK_FREQ_MHZ $::env(CLK_FREQ_MHZ)
} else {
  puts "Warning: Environment CLK_FREQ_MHZ is not defined. Use $CLK_FREQ_MHZ MHz by default."
}

set CLK_PERIOD_NS [expr 1000.0 / $CLK_FREQ_MHZ]

set clk_port [get_ports $clk_port_name]
create_clock -name core_clock -period $CLK_PERIOD_NS $clk_port
