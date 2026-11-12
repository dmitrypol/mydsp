# Shared helpers for the integration tests: start and stop a dsp-server process.

# Starts the server with any extra flags and waits for its banner; returns the pipe channel (pass to serverStop).
proc serverStart {executable port args} {
    set channel [open [list | $executable {*}$args] r]
    set bannerLine [gets $channel]
    if {$bannerLine ne "DSP server listening on port $port"} {
        error "Unexpected server banner: $bannerLine"
    }
    return $channel
}

# Kills the server behind channel and closes the channel; returns nothing.
proc serverStop {channel} {
    exec kill {*}[pid $channel]
    catch {close $channel}
}
