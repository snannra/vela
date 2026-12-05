# VELA BLE protocol proposal, version 1

This specifies a future transport; the current code implements serialization and a
mockable transport interface only. There is no GATT server, Bluetooth connection,
battery sensor, phone app, or persistent summary queue yet. Do not represent these
as functioning features. The values are measurements or estimates as documented
below, and unavailable readings are encoded explicitly. Heart rate is experimental
and unvalidated on physical hardware.

## Discovery and security

A future device exposes the custom VELA service UUID
`6e4e0000-4f52-4e41-9f92-6db3afaaef8b`. The seven characteristics use the
same UUID with the first group set to `6e4e0001` through `6e4e0007`, matching
the kind numbers below. UUIDs and the following byte format are the proposed v1
contract; changes after deployment require a new version or service.

All characteristics are readable. Daily, heart and active workout may notify;
configuration is writable with response. Summary may indicate when a new summary
is available after MTU negotiation. The future implementation must require an
authenticated, encrypted connection for configuration writes and workout data,
and must not accept untrusted writes before that policy is implemented. It must
validate complete writes before applying them, reject unsupported versions, lengths,
field values and kinds, and report an ATT error; a failed write changes nothing.
There is no control characteristic and no remote workout-start/stop command.

## Common wire rules

Each characteristic value begins with byte `1` (protocol version) and a kind
byte. All multibyte integers are unsigned little-endian. No native struct layout,
floats, NUL terminators or padding are transmitted. Numeric sentinel `0xffff`
means an unavailable 16-bit quantity and `0xffffffff` an unavailable 32-bit
quantity; battery uses `0xff`. Zero is an actual zero where valid, never an
unavailable heart rate. A client rejects unknown versions and unexpected lengths
or kinds. Lengths below include the two-byte header. Values in this version are:

| Kind | Value | Length | Payload fields in order |
|---|---|---:|---|
| 1 | Device information | 12 | firmware major, minor, patch (u16 each); capability bitmask u32 |
| 2 | Battery | 3 | percentage u8, 0–100 or unavailable (255) |
| 3 | Daily steps | 6 | steps u32, or unavailable |
| 4 | Heart rate | 4 | beats per minute u16, 30–240 or unavailable |
| 5 | Active workout | 28 | workout record below |
| 6 | Completed summary | 28 | workout record below |
| 7 | Configuration | 6 | walking step length mm u16; running step length mm u16 |

Capabilities are zero until individual feature bits are specified and implemented;
unknown set bits must be ignored. Daily currently means *since boot*, not a
calendar day, until a reliable clock and reset policy exist. The `u32` unavailable
sentinel is reserved; counters must saturate at `0xfffffffe` rather than wrap.

Workout record offsets (relative to beginning of the characteristic value):

| Offset | Field |
|---:|---|
| 2 | boot-local nonzero workout ID, u32 |
| 6 | activity u8: walking=1, running=2, lifting=3, cycling=4, Muay Thai=5, general=6 |
| 7 | state u8: active=1, paused=2, finished=3 |
| 8 | elapsed duration in milliseconds, u32 |
| 12 | active duration in milliseconds, u32; at most elapsed duration |
| 16 | workout steps u32; `0xffffffff` if unavailable |
| 20 | estimated distance in centimetres u32; `0xffffffff` if unavailable |
| 24 | cadence in steps/minute u16; `0xffff` if unavailable |
| 26 | current heart rate for active workout, final valid heart rate for summary, u16; `0xffff` if unavailable |

An active record may have state active or paused; a summary must have state
finished. When no workout is active, the GATT implementation must indicate no
value (for example, an ATT error) rather than send a fabricated all-zero record.
Durations reserve the sentinel and saturate at `0xfffffffe` ms. This limits a
single encoded duration to approximately 49.7 days; longer sessions require a
future protocol version. Distance depends on configurable step lengths and is
an estimate. Elapsed and active durations have different meanings; the future
tracking implementation must define and uphold its active-time policy.

Configuration step lengths must both be in the inclusive range 100–3000 mm.
Writes are complete six-byte frames and are atomic. The current configuration
codec accepts and decodes these values, but does not persist or apply them to the
firmware. A transport integration must expose only capabilities that work.

## Synchronization and limits

After connection the client discovers the service, reads device/version and
capabilities, then reads desired current values before subscribing to updates.
Notifications are hints rather than durable delivery: after reconnect, re-read
all desired state. A client must treat steps as since boot and detect decreases as
a possible reboot; without a boot identifier it cannot deduplicate or merge
across resets reliably. Workout IDs are unique only within one boot. No backlog,
acknowledgement, reliable history or lossless offline synchronization is promised.
A future GATT server may expose only the most recent completed summary in RAM;
that is not yet implemented. Any persistent history and conflict resolution are
future work.

A 28-byte workout record exceeds the 20-byte notification payload available at
the default 23-byte ATT MTU. Read it with ATT long-read support, or negotiate an
ATT MTU of at least 31 before sending the complete value as a notification or
indication. Do not truncate, fragment without an explicitly versioned framing
protocol, or assume a phone accepts an MTU request. Timing, connection recovery,
security, MTU negotiation and interoperability with iOS require hardware tests.

## Native verification

```
g++ -std=c++17 -Wall -Wextra -Werror -DVELA_STANDALONE_TESTS -Iinclude src/BleProtocol.cpp test/test_ble/test_main.cpp -o /tmp/vela-ble-test
/tmp/vela-ble-test
```

Tests cover byte order, exact frames, bounds, invalid sentinels, configuration
round trips and atomic rejection, state validation, and a mock transport. The
mock cannot validate Bluetooth radio, encryption, actual ATT behavior or iOS.
