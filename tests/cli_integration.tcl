# Check that the starter executable exits successfully without output.
set executable [file normalize [lindex $argv 0]]
set output [exec -keepnewline $executable << ""]
if {$output ne ""} {
    error "Expected no output from the starter executable"
}
puts "PASS: starter executable integration check"
