# Check encoder output through the test-only protocol driver, without CLI line handling.
set driverExecutable [file normalize [lindex $argv 0]]

# Encodes a typed value and compares all output bytes; returns nothing and owns no allocations.
proc protocolExpectEncoded {executable type value expected} {
    set channel [open [list | $executable $type $value] r]
    fconfigure $channel -translation binary -encoding binary
    set encoded [read $channel]
    close $channel
    if {$encoded ne $expected} {
        error "Expected [binary encode hex $expected], received [binary encode hex $encoded]"
    }
}

protocolExpectEncoded $driverExecutable string "hello" "\$5\r\nhello\r\n"
protocolExpectEncoded $driverExecutable string "" "\$0\r\n\r\n"
protocolExpectEncoded $driverExecutable string "a\r\nb" "\$4\r\na\r\nb\r\n"
set utf8Bytes [encoding convertto utf-8 "héllo"]
protocolExpectEncoded $driverExecutable string "héllo" "\$6\r\n${utf8Bytes}\r\n"
protocolExpectEncoded $driverExecutable string "hello world!" "\$12\r\nhello world!\r\n"

protocolExpectEncoded $driverExecutable integer 0 ":0\r\n"
protocolExpectEncoded $driverExecutable integer 42 ":42\r\n"
protocolExpectEncoded $driverExecutable integer -7 ":-7\r\n"
protocolExpectEncoded $driverExecutable integer -9223372036854775808 ":-9223372036854775808\r\n"
protocolExpectEncoded $driverExecutable integer 9223372036854775807 ":9223372036854775807\r\n"

foreach value {"" abc 7tail 9223372036854775808 -9223372036854775809} {
    set failed [catch {exec $driverExecutable integer $value} output options]
    if {!$failed || [lindex [dict get $options -errorcode] 0] ne "CHILDSTATUS" ||
        [lindex [dict get $options -errorcode] 2] != 1} {
        error "Expected integer input '$value' to be rejected with exit status 1"
    }
}

protocolExpectEncoded $driverExecutable decode-string "\$5\r\nhello\r\n" "hello"
protocolExpectEncoded $driverExecutable decode-string "\$0\r\n\r\n" ""
protocolExpectEncoded $driverExecutable decode-string "\$4\r\na\r\nb\r\n" "a\r\nb"
protocolExpectEncoded $driverExecutable decode-string "\$6\r\nhéllo\r\n" $utf8Bytes
protocolExpectEncoded $driverExecutable decode-string "\$12\r\nhello world!\r\n" "hello world!"

foreach frame [list "" "hello" ":5\r\nhello\r\n" "\$" "\$5" "\$5\r" \
    "\$\r\n\r\n" "\$-1\r\n\r\n" "\$+5\r\nhello\r\n" "\$ 5\r\nhello\r\n" \
    "\$5x\r\nhello\r\n" "\$5\nhello\r\n" "\$5\rxhello\r\n" \
    "\$5\r\n" "\$5\r\nhell" "\$5\r\nhello" "\$5\r\nhello\r" \
    "\$4\r\nhello\r\n" "\$6\r\nhello\r\n" "\$5\r\nhello\n\r" \
    "\$0\r\n" "\$5\r\nhello\r\nextra" "\$0\r\n\r\n\$0\r\n\r\n" \
    "\$18446744073709551615\r\n\r\n" "\$18446744073709551616\r\n\r\n" \
    "\$999999999999999999999999999999999999\r\n\r\n"] {
    set failed [catch {exec $driverExecutable decode-string $frame} output options]
    if {!$failed || [lindex [dict get $options -errorcode] 0] ne "CHILDSTATUS" ||
        [lindex [dict get $options -errorcode] 2] != 1} {
        error "Expected string frame [binary encode hex $frame] to be rejected with exit status 1"
    }
}
puts "PASS: protocol string encoding/decoding and integer integration check"
