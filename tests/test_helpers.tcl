# Shared helpers for the integration tests: start and stop a dsp-server process.

# Starts the server with any extra flags and waits for its banner; returns the pipe channel (pass to serverStop).
proc serverStart {executable port args} {
    set channel [open [list | $executable {*}$args] r]
    set bannerLine [gets $channel]
    if {$bannerLine ne "DSP server listening on port $port"} {
        serverStop $channel
        error "Unexpected server banner: $bannerLine"
    }
    return $channel
}

# Finds an available loopback port; returns its number and closes the temporary listener.
proc serverUnusedPort {} {
    set listener [socket -server {apply {{channel host port} {close $channel}}} -myaddr 127.0.0.1 0]
    set port [lindex [fconfigure $listener -sockname] 2]
    close $listener
    return $port
}

# Kills the server behind channel and closes the channel; returns nothing.
proc serverStop {channel} {
    exec kill {*}[pid $channel]
    catch {close $channel}
}
