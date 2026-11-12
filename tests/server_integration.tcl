# Check that the starter server executable exits successfully without output.
set executable [file normalize [lindex $argv 0]]
set output [exec -keepnewline $executable << ""]
if {$output ne ""} {
    error "Expected no output from the starter server executable"
}
puts "PASS: server integration check"
