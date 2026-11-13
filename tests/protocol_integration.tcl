# Check encoder output through the test-only protocol driver, without CLI line handling.
set driverExecutable [file normalize [lindex $argv 0]]

# Encodes a string and compares all output bytes; returns nothing and owns no allocations.
proc protocolExpectString {executable value expected} {
    set channel [open [list | $executable string $value] r]
    fconfigure $channel -translation binary -encoding binary
    set encoded [read $channel]
    close $channel
    if {$encoded ne $expected} {
        error "Expected [binary encode hex $expected], received [binary encode hex $encoded]"
    }
}

protocolExpectString $driverExecutable "hello" "\$5\r\nhello\r\n"
protocolExpectString $driverExecutable "" "\$0\r\n\r\n"
protocolExpectString $driverExecutable "a\r\nb" "\$4\r\na\r\nb\r\n"
set utf8Bytes [encoding convertto utf-8 "héllo"]
protocolExpectString $driverExecutable "héllo" "\$6\r\n${utf8Bytes}\r\n"
protocolExpectString $driverExecutable "hello world!" "\$12\r\nhello world!\r\n"
puts "PASS: protocol string integration check"
