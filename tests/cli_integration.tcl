# Check strings echoed by the real server and decoded by the CLI.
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
    if {$output ne "Connected to 127.0.0.1:6379\n$expected"} {
        error "Unexpected client output: $output"
    }
    set received [read $serverChannel [string length $expected]]
    if {$received ne $expected} {
        error "Expected [binary encode hex $expected], received [binary encode hex $received]"
    }
}

# Opens the real CLI in a pseudo-terminal; returns a channel the caller closes.
proc cliTerminalOpen {executable args} {
    if {$::tcl_platform(os) eq "Darwin"} {
        set command [list script -q /dev/null $executable {*}$args]
    } else {
        set command [list script -q -c [list $executable {*}$args] /dev/null]
    }
    set channel [open [linsert $command 0 |] r+]
    fconfigure $channel -translation binary -encoding binary -blocking 0 -buffering none
    return $channel
}

# Waits for an interactive prompt; returns nothing and owns no allocations.
proc cliExpectPrompt {channel {port 6379}} {
    set output ""
    set deadline [expr {[clock milliseconds] + 2000}]
    while {![string match "*127.0.0.1:$port> " $output]} {
        append output [read $channel]
        if {[clock milliseconds] >= $deadline || [eof $channel]} {
            error "Expected interactive CLI prompt, got: $output"
        }
        after 10
    }
}

# Checks prompts before and after input; returns nothing and closes its terminal channel.
proc cliExpectInteractive {executable serverChannel {port 6379} args} {
    set channel [cliTerminalOpen $executable {*}$args]
    try {
        cliExpectPrompt $channel $port
        puts -nonewline $channel "hello\n"
        flush $channel
        cliExpectPrompt $channel $port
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

# Sends malformed reply bytes; returns nothing and closes its accepted socket.
proc cliSendInvalidReply {channel host port} {
    fconfigure $channel -translation binary -buffering none
    puts -nonewline $channel "invalid reply\r\n"
    close $channel
    set ::cliDisconnected 1
}

# Checks a child failure status; returns nothing and closes the caller's pipeline channel.
proc cliExpectFailedExit {channel} {
    set failed [catch {close $channel} result options]
    if {!$failed} {
        error "Expected CLI exit status 1 after disconnect"
    }
    set errorCode [dict get $options -errorcode]
    if {[lindex $errorCode 0] ne "CHILDSTATUS" || [lindex $errorCode 2] != 1} {
        error "Expected CLI exit status 1 after disconnect: $result"
    }
}

# Checks a peer failure is reported; returns nothing and closes listener and CLI channels.
proc cliExpectPeerFailure {executable port callback errorPattern} {
    set ::cliDisconnected 0
    set listener [socket -server $callback -myaddr 127.0.0.1 $port]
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
        if {![regexp $errorPattern $output]} {
            error "Expected a connection error, got: $output"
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
    # The CLI waits for and displays each reply on the same connection.
    cliExpectDecoded $cliExecutable $serverChannel "one\ntwo\n" "one\ntwo\n"
    cliExpectInteractive $cliExecutable $serverChannel
} finally {
    serverStop $serverChannel
}
cliExpectPeerFailure $cliExecutable $serverPort cliDisconnectClient {send:|receive server reply}
cliExpectPeerFailure $cliExecutable $serverPort cliSendInvalidReply {Invalid server reply}
set customPort [serverUnusedPort]
set serverChannel [serverStart $serverExecutable $customPort --port $customPort --verbose]
try {
    cliExpectInteractive $cliExecutable $serverChannel $customPort --port $customPort
} finally {
    serverStop $serverChannel
}
puts "PASS: cli integration check"
