# Check client connections, the --verbose flag, and startup failure when TCP port 6379 is occupied.
source [file join [file dirname [info script]] test_helpers.tcl]
set serverExecutable [file normalize [lindex $argv 0]]
set serverPort 6379
set quietWaitMilliseconds 200

# Checks exact reply bytes with a deadline; returns nothing and owns no allocations.
proc clientExpectReply {clientSocket expectedReply} {
    fconfigure $clientSocket -blocking 0
    set reply ""
    set deadline [expr {[clock milliseconds] + 2000}]
    while {[string length $reply] < [string length $expectedReply]} {
        append reply [read $clientSocket]
        if {[clock milliseconds] >= $deadline || [eof $clientSocket]} {
            error "Expected encoded echo reply, got: [binary encode hex $reply]"
        }
        after 10
    }
    if {$reply ne $expectedReply} {
        error "Echo reply bytes differ: [binary encode hex $reply]"
    }
}

# Sends a frame and optionally checks its reply; returns nothing and closes its socket.
proc clientSendFrame {port frame {expectedReply ""}} {
    set clientSocket [socket 127.0.0.1 $port]
    fconfigure $clientSocket -translation binary -encoding binary
    try {
        puts -nonewline $clientSocket $frame
        flush $clientSocket
        if {$expectedReply ne ""} {
            clientExpectReply $clientSocket $expectedReply
        }
    } finally {
        close $clientSocket
    }
}

# Checks that the server printed the PING it received; returns nothing.
proc serverExpectLoggedPing {serverChannel} {
    set loggedLine [read $serverChannel 4]
    if {$loggedLine ne "PING"} {
        error "Expected server to print PING, got: $loggedLine"
    }
}

# Waits briefly and checks that the server printed nothing; returns nothing.
proc serverExpectSilence {serverChannel waitMilliseconds} {
    after $waitMilliseconds
    fconfigure $serverChannel -blocking 0
    set output [read $serverChannel]
    fconfigure $serverChannel -blocking 1
    if {$output ne ""} {
        error "Expected server to print nothing, got: $output"
    }
}

# Checks that another server exits with a bind error; returns nothing.
proc serverStartupReject {executable} {
    set failed [catch {exec $executable 2>@1} output options]
    if {!$failed} {
        error "Expected startup to fail while the port is occupied"
    }
    set errorCode [dict get $options -errorcode]
    if {[lindex $errorCode 0] ne "CHILDSTATUS" || [lindex $errorCode 2] != 1} {
        error "Expected exit status 1, got: $errorCode"
    }
    if {![string match "bind: *" $output]} {
        error "Expected a bind error, got: $output"
    }
    if {[string first "DSP server listening" $output] >= 0} {
        error "Failed server printed a success banner: $output"
    }
}

set serverChannel [serverStart $serverExecutable $serverPort]
try {
    clientSendFrame $serverPort "\$4\r\nPING\r\n" "\$4\r\nPING\r\n"
    clientSendFrame $serverPort "\$0\r\n\r\n" "\$0\r\n\r\n"
    # Re-encoding normalizes the header rather than copying the received bytes.
    clientSendFrame $serverPort "\$04\r\nPING\r\n" "\$4\r\nPING\r\n"
    serverExpectSilence $serverChannel $quietWaitMilliseconds
    serverStartupReject $serverExecutable
} finally {
    serverStop $serverChannel
}

set serverChannel [serverStart $serverExecutable $serverPort --verbose]
try {
    clientSendFrame $serverPort "\$4\r\nPING\r\n" "\$4\r\nPING\r\n"
    serverExpectLoggedPing $serverChannel
    clientSendFrame $serverPort "invalid frame\r\n"
    serverExpectSilence $serverChannel $quietWaitMilliseconds
    clientSendFrame $serverPort "\$0\r\n\r\n" "\$0\r\n\r\n"
    serverExpectSilence $serverChannel $quietWaitMilliseconds
    clientSendFrame $serverPort "\$4\r\nPING\r\n" "\$4\r\nPING\r\n"
    serverExpectLoggedPing $serverChannel
} finally {
    serverStop $serverChannel
}
puts "PASS: server integration check"
