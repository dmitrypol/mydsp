# Check string encoding through the real CLI and the verbose server's received bytes.
source [file join [file dirname [info script]] test_helpers.tcl]
set cliExecutable [file normalize [lindex $argv 0]]
set serverExecutable [file normalize [lindex $argv 1]]
set serverPort 6379

# Sends input through the CLI and compares exact server bytes; returns nothing and owns no allocations.
proc cliExpectEncoded {executable serverChannel input expected} {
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
    cliExpectEncoded $cliExecutable $serverChannel "hello\n" "\$6\r\nhello\n\r\n"
    # An empty input line still contains one newline byte.
    cliExpectEncoded $cliExecutable $serverChannel "\n" "\$1\r\n\n\r\n"
    # Each line becomes its own string on the same connection.
    cliExpectEncoded $cliExecutable $serverChannel "one\ntwo\n" "\$4\r\none\n\r\n\$4\r\ntwo\n\r\n"
    # EOF without a newline preserves exactly the five input bytes.
    cliExpectEncoded $cliExecutable $serverChannel "hello" "\$5\r\nhello\r\n"
} finally {
    serverStop $serverChannel
}
puts "PASS: cli integration check"
