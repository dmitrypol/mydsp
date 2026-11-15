# Check shared port arguments through the real server and CLI.
source [file join [file dirname [info script]] test_helpers.tcl]
set cliExecutable [file normalize [lindex $argv 0]]
set serverExecutable [file normalize [lindex $argv 1]]

# Checks invalid port arguments fail before networking; returns nothing and owns no channels.
proc portExpectRejected {executable arguments} {
    set failed [catch {exec $executable {*}$arguments 2>@1} output options]
    if {!$failed} {
        error "Expected invalid port arguments to fail: $arguments"
    }
    set errorCode [dict get $options -errorcode]
    if {[lindex $errorCode 0] ne "CHILDSTATUS" || [lindex $errorCode 2] != 1} {
        error "Expected exit status 1 for: $arguments"
    }
    if {![string match "*port*" $output] || [string match "*Connected*" $output]} {
        error "Expected a port argument error, got: $output"
    }
}

set serverPort [serverUnusedPort]
set serverChannel [serverStart $serverExecutable $serverPort --port $serverPort --verbose]
try {
    set output [exec -keepnewline $cliExecutable --port $serverPort << "hello\n"]
    if {$output ne "Connected to 127.0.0.1:$serverPort\nhello\n"} {
        error "Unexpected custom-port echo output: $output"
    }
    if {[read $serverChannel 6] ne "hello\n"} {
        error "Custom port did not preserve verbose logging"
    }
} finally {
    serverStop $serverChannel
}

# --verbose works before --port too, and port numbers are parsed as decimal.
set serverChannel [serverStart $serverExecutable $serverPort --verbose --port 0$serverPort]
try {
    set output [exec -keepnewline $cliExecutable --port 0$serverPort << "hello\n"]
    if {$output ne "Connected to 127.0.0.1:$serverPort\nhello\n"} {
        error "Unexpected decimal-port output: $output"
    }
} finally {
    serverStop $serverChannel
}

foreach executable [list $serverExecutable $cliExecutable] {
    foreach arguments {{--port} {--port {}} {--port 0} {--port 65536} {--port -1} \
                       {--port abc} {--port 12x} {--port +12} {--port { 12}} \
                       {--port 99999999999999999999999999999999}} {
        portExpectRejected $executable $arguments
    }
}
puts "PASS: configurable port integration check"
