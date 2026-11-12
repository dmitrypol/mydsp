# Check client connections and startup failure when TCP port 6379 is occupied.
source [file join [file dirname [info script]] test_helpers.tcl]
set serverExecutable [file normalize [lindex $argv 0]]
set serverPort 6379

# Connects to the server and disconnects; returns nothing.
proc clientConnect {port} {
    set clientSocket [socket 127.0.0.1 $port]
    close $clientSocket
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
    clientConnect $serverPort
    serverStartupReject $serverExecutable
    clientConnect $serverPort
} finally {
    serverStop $serverChannel
}
puts "PASS: server integration check"
