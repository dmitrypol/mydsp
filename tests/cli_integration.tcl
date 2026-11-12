# Check that the client connects to a running server on port 6379 and forwards stdin.
source [file join [file dirname [info script]] test_helpers.tcl]
set cliExecutable [file normalize [lindex $argv 0]]
set serverExecutable [file normalize [lindex $argv 1]]
set serverPort 6379

set serverChannel [serverStart $serverExecutable $serverPort --verbose]
try {
    set output [exec -keepnewline $cliExecutable << "hello\r\n"]
    set loggedLine [gets $serverChannel]
} finally {
    serverStop $serverChannel
}
if {$output ne "Connected to 127.0.0.1:$serverPort\n"} {
    error "Unexpected client output: $output"
}
if {$loggedLine ne "hello"} {
    error "Expected server to print hello, got: $loggedLine"
}
puts "PASS: cli integration check"
