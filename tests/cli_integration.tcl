# Check strings sent through the real CLI and decoded by the verbose server.
source [file join [file dirname [info script]] test_helpers.tcl]
set cliExecutable [file normalize [lindex $argv 0]]
set serverExecutable [file normalize [lindex $argv 1]]
set serverPort 6379

# Sends input through the CLI and compares exact server bytes; returns nothing and owns no allocations.
proc cliExpectDecoded {executable serverChannel input expected} {
    set cliChannel [open [list | $executable] r+]
    fconfigure $cliChannel -translation binary -encoding binary
    puts -nonewline $cliChannel $input
    close $cliChannel write
    set output [read $cliChannel]
    close $cliChannel
    if {$output ne "Connected to 127.0.0.1:6379\n"} {
        error "Unexpected client output: $output"
    }
    set received [read $serverChannel [string length $expected]]
    if {$received ne $expected} {
        error "Expected [binary encode hex $expected], received [binary encode hex $received]"
    }
}

set serverChannel [serverStart $serverExecutable $serverPort --verbose]
fconfigure $serverChannel -translation binary -encoding binary
try {
    # fgets keeps the newline, so hello plus Enter is six payload bytes.
    cliExpectDecoded $cliExecutable $serverChannel "hello\n" "hello\n"
    # An empty input line still contains one newline byte.
    cliExpectDecoded $cliExecutable $serverChannel "\n" "\n"
    # EOF without a newline preserves exactly the five input bytes.
    cliExpectDecoded $cliExecutable $serverChannel "hello" "hello"
} finally {
    serverStop $serverChannel
}
puts "PASS: cli integration check"
