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

# Opens the real CLI in a pseudo-terminal; returns a channel the caller closes.
proc cliTerminalOpen {executable} {
    if {$::tcl_platform(os) eq "Darwin"} {
        set command [list script -q /dev/null $executable]
    } else {
        set command [list script -q -c [list $executable] /dev/null]
    }
    set channel [open [linsert $command 0 |] r+]
    fconfigure $channel -translation binary -encoding binary -blocking 0 -buffering none
    return $channel
}

# Waits for an interactive prompt; returns nothing and owns no allocations.
proc cliExpectPrompt {channel} {
    set output ""
    set deadline [expr {[clock milliseconds] + 2000}]
    while {![string match "*127.0.0.1:6379> " $output]} {
        append output [read $channel]
        if {[clock milliseconds] >= $deadline || [eof $channel]} {
            error "Expected interactive CLI prompt, got: $output"
        }
        after 10
    }
}

# Checks prompts before and after input; returns nothing and closes its terminal channel.
proc cliExpectInteractive {executable serverChannel} {
    set channel [cliTerminalOpen $executable]
    try {
        cliExpectPrompt $channel
        puts -nonewline $channel "hello\n"
        flush $channel
        cliExpectPrompt $channel
        if {[read $serverChannel 6] ne "hello\n"} {
            error "Interactive CLI did not forward input"
        }
        puts -nonewline $channel "\004"
        flush $channel
        fconfigure $channel -blocking 1
        read $channel
    } finally {
        catch {exec kill {*}[pid $channel]}
        catch {close $channel}
    }
}

# Disconnects a real client immediately; returns nothing and closes its accepted socket.
proc cliDisconnectClient {channel host port} {
    close $channel
    set ::cliDisconnected 1
}

# Checks a child exit status; returns nothing and closes the caller's pipeline channel.
proc cliExpectFailedExit {channel} {
    set failed [catch {close $channel} result options]
    if {!$failed} {
        error "Expected CLI exit status 1 after send failure"
    }
    set errorCode [dict get $options -errorcode]
    if {[lindex $errorCode 0] ne "CHILDSTATUS" || [lindex $errorCode 2] != 1} {
        error "Expected CLI exit status 1 after send failure: $result"
    }
}

# Checks that a disconnected peer produces a reported send failure; returns nothing and closes channels.
proc cliExpectSendFailure {executable port} {
    set ::cliDisconnected 0
    set listener [socket -server cliDisconnectClient -myaddr 127.0.0.1 $port]
    set channel [open [list | $executable 2>@1] r+]
    try {
        fconfigure $channel -buffering none
        gets $channel
        vwait ::cliDisconnected
        after 100
        foreach line {first second third} {
            catch {puts $channel $line}
            after 50
        }
        catch {close $channel write}
        set output [read $channel]
        cliExpectFailedExit $channel
        if {![string match "*send:*" $output]} {
            error "Expected a send error, got: $output"
        }
    } finally {
        catch {close $channel}
        close $listener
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
    cliExpectInteractive $cliExecutable $serverChannel
} finally {
    serverStop $serverChannel
}
cliExpectSendFailure $cliExecutable $serverPort
puts "PASS: cli integration check"
