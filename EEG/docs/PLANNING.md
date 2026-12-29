# Perun32 Driver — Architecture & Implementation Plan

**Status:** architecture complete; implementation not started
**Last updated:** 2026-09-10

---

## 0. How to use this document

This is the **build plan**: what we are making, how it is structured, and what is done.

Its companion is [`PERUN32_PROTOCOL.md`](PERUN32_PROTOCOL.md) — the **hardware
specification**, reverse-engineered from the legacy Python/C++ driver in
`perun_lsl_driver_OLD/`. That document says what the device does. This one says what we
build. Where a design decision here is forced by hardware behaviour, it cites the
protocol document by section (e.g. "§3.2").

Two rules for keeping this document honest:

1. **A box is only checked when the code runs on real hardware.** Compiling is not done.
2. **Every requirement gets an ID** (`R-1`, `R-2`, …) so architecture and tasks can point
   back at the reason they exist.

---

## 1. Requirements

Numbered as they are agreed. `MUST` = driver is not finished without it. `SHOULD` =
wanted, can ship without. `WON'T` = explicitly out of scope, recorded so it does not creep
back in.

### 1.0 Product overview

A headless acquisition program running on a **Raspberry Pi Zero 2 W**, cabled to the
Perun32 amplifier over USB. It pulls the sample stream off the amplifier and republishes
it as an **LSL outlet on the local network**, so other machines can subscribe and
time-align EEG with other recording modalities.

Operation is **long-term**: continuous acquisition for 24 hours a day across several days,
interrupted only by battery changes. Started from a script or service on the Pi; runs
unattended thereafter.

| ID | Priority | Requirement | Notes |
|---|---|---|---|
| R-1 | MUST | Run on Raspberry Pi Zero 2 W, headless | ARM64, 512 MB RAM, 2.4 GHz Wi-Fi only |
| R-2 | MUST | Acquire the sample stream from Perun32 over USB | protocol §7, §8 |
| R-3 | MUST | Publish samples to an LSL outlet reachable on the local network | consumers subscribe for multi-modal sync |
| R-4 | MUST | Selectable subset of channels to transmit | host-side filtering, see D-2 |
| R-5 | MUST | Selectable sampling rate | device-side config, see D-2 |
| R-6 | MUST | Sustain continuous acquisition 24 h/day for several days | survives battery-change interruptions |
| R-7 | SHOULD | Electrode impedance measurement | deferred to late phase, protocol §11 |
| R-8 | SHOULD | Expose any further device-supported options once identified | protocol §5.10 limits what is actually settable |
| R-9 | MUST | Launchable from a script or service, unattended thereafter | no interactive UI |
| R-10 | MUST | Acquisition parameters arrive from a remote operator, not from a local human editing files by hand | rate, channel subset, mode |
| R-11 | MUST | Remote start and stop of acquisition | reconfigure = stop, rewrite config, start |
| R-12 | MUST | Clean shutdown on `SIGTERM`: run the device stop sequence before exiting | protocol §7; killing the process leaves the ADC powered and draining the battery |

### 1.1 Scope boundary

This plan covers **Perun32 handling only**: the device library, the acquisition daemon,
and the control agent that supervises them on the Pi.

The wider system is called **Yggdrasil** — EEG plus video plus further modalities, with a
remote operator UI coordinating them. Everything outside Perun32 acquisition is context,
not work planned here. The remote UI in particular is somebody else's component; this plan
stops at the agent that receives its commands.

### 1.2 Out of scope

- The remote operator UI itself
- Other Yggdrasil modalities (video, etc.)
- Cross-modality synchronisation logic beyond publishing correct LSL timestamps
- Any kernel-side code (D-3)

---

## 2. Constraints

Facts that limit the design. Not negotiable unless the fact changes.

| ID | Constraint | Source |
|---|---|---|
| C-1 | Language is C++17 (`CMakeLists.txt:4`). No `std::format`, no `std::span`, no concepts. | build config |
| C-2 | Transport is libusb-1.0. Windows builds fetch `libusb-cmake` v1.0.30-0; Linux links system `usb-1.0`. | `CMakeLists.txt:8-24` |
| C-3 | Development and testing run under WSL2 via CLion. Device reaches WSL only after `usbipd attach` from Windows, and needs the udev rule from §1.6 of the protocol doc. | environment |
| C-4 | Device is vendor-specific class (`bInterfaceClass = 0xFF`). No class driver, no self-describing semantics. Everything above the endpoint layer comes from the protocol document. | protocol §1.7 |
| C-5 | Sample stream is **isochronous**. Lost packets are not retransmitted by USB; the driver must tolerate gaps rather than assume delivery. | protocol §3.3, verified on hardware |
| C-6 | Only one process may own the amplifier at a time. The legacy stack takes a host-side lock; if it is running, our driver cannot claim the interface. | protocol §1.5 |
| C-7 | Deployment target is a Pi Zero 2 W: quad Cortex-A53, **512 MB RAM**, one USB 2.0 OTG data port, **2.4 GHz Wi-Fi only**. Memory and network headroom are both limited. | R-1 |
| C-8 | The device offers **no channel-mask and no gain setting**. Every channel is always sampled at PGA gain 12; the wire always carries all 32 channels plus the event byte. | protocol §5.10 |
| C-9 | Sampling rate is changeable **only** by sending a different precomputed `config_*` blob, and only while stopped. It also dictates the USB alt setting (alt 3 at 16 kHz, alt 4 otherwise). | protocol §5.5, §7 |

---

## 3. Verified hardware facts

Confirmed by descriptor dump on the actual board, not inherited from the legacy code.
Full detail in protocol §3.

```
VID:PID          16d0:0fab
configurations   1
interfaces       1  (interface number 0)
alt settings     5  (0..4)

alt 0   no endpoints                                    idle
alt 1   0x06 bulk 512 OUT, 0x88 bulk 512 IN             command channel
alt 2   + 0x82 bulk 512 IN                              unused by legacy driver
alt 3   + 0x82 ISO 450 IN, bInterval 1                  streaming, 16 kHz only
alt 4   + 0x82 ISO 450 IN, bInterval 2                  streaming, all other rates
```

`bmAttributes & 0x03`: `0x82` reads `1` (isochronous) in alts 3 and 4, `2` (bulk)
everywhere else. Matches the protocol document exactly.

**Still unread on this board:** `bcdDevice`. It selects the hardware revision (a/b/c/d)
and therefore the channel count and electrode map — protocol §1.1, §10.2. Cheap to add:
it is a field of `libusb_device_descriptor`, already populated during enumeration.

---

## 4. Architecture


### 4.1 Layering

Three components on the Pi. The boundary between them is deliberate: the process that must
survive days of isochronous streaming never touches the network.

```
   remote operator UI                         (out of scope)
            |
            |  transport: SSH + script now, MQTT or TCP later
            v
   +--------------------------+
   |  control agent  (Lua)    |   long-lived, supervised by systemd
   |  - receives commands     |   network-facing
   |  - validates settings    |
   |  - writes config file    |
   |  - starts / stops daemon |
   |  - reports status        |
   +--------------------------+
            |  config file  +  spawn  +  SIGTERM
            v
   +--------------------------+
   |  acquisition daemon (C++)|   comes and goes, one per recording
   |  - reads config at start |   no network input
   |  - creates LSL outlet    |
   |  - pushes samples        |
   |  - reconnect on unplug   |
   +--------------------------+
            |  library calls
            v
   +--------------------------+
   |  device library (C++)    |   no LSL, no config, no daemon logic
   |  - libusb ownership      |
   |  - Perun32 protocol      |
   |  - decode, scale, time   |
   +--------------------------+
            |  libusb
            v
        Perun32 amplifier
```

**Why the network is kept out of the daemon.** A network listener is attack surface and a
bug source, and putting it in the streaming process forces a concurrent state machine —
sockets plus USB transfers — into the one place concurrency bugs are least affordable. A
crash in the agent leaves a running recording untouched.

**Test for the library boundary:** swap LSL for a file writer and `libperun32` must not
change; swap the Perun32 for another amplifier and the daemon must barely change.

**Agent-to-daemon interface** is config file, process spawn, and `SIGTERM`. Nothing else.
Because the transport never reaches past the agent, the choice of SSH versus MQTT versus
TCP changes no C++ at all.

### 4.2 Runtime lifecycle

1. Pi boots. Agent starts under systemd, `Restart=always`. **Daemon is not running**, no
   device held.
2. Agent waits for commands. Idle.
3. Operator sends settings: sampling rate, channel subset, mode.
4. Agent validates them and writes the config file.
5. Operator sends start. Agent spawns the daemon.
6. Daemon reads config, **logs the effective configuration** (D-7), opens the device,
   handshakes, sends the `config_<rate>` blob, creates the LSL outlet.
7. Streams. Consumers subscribe over the network.
8. If the amplifier is unplugged or fails, the daemon retries enumeration and
   re-handshakes. (A **battery** change is different — it kills the whole Pi. See Risk-3.)
9. Operator sends stop. Agent sends `SIGTERM`. Daemon runs the device stop sequence
   (`stop`, `pwr_off`), releases the interface, exits (R-12).
10. Reconfigure repeats from step 3.

Agent keeps running throughout — supervising the daemon, noticing unexpected exits, and
reporting status. The daemon is the short-lived component, one instance per recording.

### 4.3 `libperun32` file layout

```
include/perun32/     public API only
                     pimpl classes, plain structs, enums, error type
                     NO libusb types (D-15)

src/                 implementation
                     internal headers and .cpp files
                     libusb lives here and nowhere else
                     transport code and transform code kept apart (D-16)
```

The daemon includes only from `include/perun32/`. With a static library nothing stops it
from reaching into `src/`, so this is a rule the team follows rather than something the
linker enforces. It still matters: it keeps the boundary clear and keeps the library
testable on its own.

### 4.4 Module inventory

Four groups. The line between transport and decode is D-16: decode code touches no device
state, so it can be tested with plain byte arrays and no hardware.

**Public API — `include/perun32/`**

| Piece | Owns / does |
|---|---|
| `DeviceInfo` | Plain struct. Identity, model, bus address. |
| `Config` | Plain struct. Sampling rate, mode. |
| `Sample` | Plain struct. Timestamp, channel values, event byte. |
| `Device` | The only real class. Pimpl (D-14). Open, configure, start, read, stop. |
| `Error` | Error type. Shape decided in §4.6. |

`enumerate()` is a **free function**, not a method: devices must be listed before a
`Device` exists, so it cannot hang off one.

**Transport — `src/usb/`**

| Piece | Owns / does |
|---|---|
| `Context` | The libusb context. One per process. RAII. |
| `enumerate()` | Finds Perun32 devices, reads `bcdDevice`, returns `DeviceInfo` list. |
| `DeviceHandle` | The libusb handle. Open, detach, claim, set alt setting, release, close. RAII. |
| `Topology` | Plain struct. Endpoint addresses, alt numbers, packet sizes. Filled once at open from the descriptors, which are then discarded. |
| `CommandChannel` | Bulk write to `0x06`, bulk read from `0x88`, masked compare. Knows *how* to send, not *what*. |
| `IsoStream` | The isochronous transfer ring. Submits transfers, collects raw buffers. |

**Protocol constants — `src/protocol/`**

| Piece | Owns / does |
|---|---|
| `ctrl_seq` | The 19 command tables, byte for byte from protocol §5.4-5.6. Each is send bytes, expected bytes, and mask. Pure data. |
| `status` | `VC_STATUS` constants: request `0xB0`, reply length 9, `READY` `0xA5`, `STARTUP` `0x51`. |

Kept apart from transport on purpose. These bytes must match the protocol document exactly,
including the five malformed ones in §5.8. Isolating them makes an audit possible without
reading any USB code.

**Transforms — `src/decode/`** — no device, no libusb

| Piece | Owns / does |
|---|---|
| `PacketDecoder` | 112 bytes into raw channel values plus event byte (protocol §8). |
| `TimeBase` | 24-bit wrap handling, offset from `get_time`, drift correction (protocol §9). |
| `ChannelMap` | Per-model channel names, reorder table, gains (protocol §10). Mostly data. |
| `Scaler` | Raw counts into microvolts (protocol §10.1). |
| `ImpedanceCalc` | Impedance maths (protocol §11). Later phase. |

### 4.5 Threading model

#### The problem

Four facts force this design.

1. **Isochronous transfers are never retried.** Bulk USB retries on error; isochronous does
   not. The device sends on a fixed schedule. If no transfer is waiting, that data is gone.
2. **libusb has no thread of its own.** Someone must call `libusb_handle_events()`
   repeatedly. Transfers only complete and callbacks only run inside that call.
3. **Transfers must be re-submitted forever.** Stop, and the ring drains while the device
   keeps sending into nothing.
4. **The slack is small and fixed.** The ring is 8 transfers of 32 packets (protocol §3.5):

   | Alt | Packet interval | Ring depth |
   |---|---|---|
   | 4 (500 Hz - 8 kHz) | 250 µs | `8 × 32 × 250 µs` = **64 ms** |
   | 3 (16 kHz) | 125 µs | `8 × 32 × 125 µs` = **32 ms** |

If the event loop stalls longer than that, samples are lost — silently, because they never
existed to be counted.

A Wi-Fi send on a Pi Zero 2 W can block for 100 ms without anything being wrong. So
**network work must never share a thread with the event loop.**

#### The model

Two threads.

```
  library thread                       daemon thread
  --------------                       -------------
  libusb_handle_events()               device.read()
  re-submit transfers                    -> pop raw bytes   (library code)
  copy raw bytes -> queue                -> decode, scale   (library code)
                                          -> return Sample
        \                                push to LSL        (daemon code)
         \                              /
          +------ bounded queue -------+
                  (raw bytes)
```

The library owns exactly **one** thread. The second thread already exists: it is the
daemon's own.

Note that decode is library *code* but runs on the daemon's *thread*. Layers and threads
are different things — a thread may cross a layer boundary, and this one does.

#### Why not a third thread for decoding

Decoding one sample is about 100 simple operations: parse a 4-byte header, convert 32
groups of 3 bytes to integers, sign-extend, reorder, multiply by gain. At 16 kHz that is
1.6 M operations per second, against roughly a billion per second per Cortex-A53 core.
Under 1% of one core at the highest rate.

**Threads solve blocking, not arithmetic.** Decoding never blocks. Network sends block, and
they already have their own thread. A third thread would add a queue, more locks, and
another way to deadlock on day two of a recording, for no measurable gain.

#### The queue

| Property | Choice | Reason |
|---|---|---|
| Contents | **Raw bytes**, not decoded samples | 112 bytes per sample instead of 264. The same memory buys more than twice the buffering. |
| Bound | **Fixed capacity, expressed in seconds** | A fixed *sample* count would mean 20 s of protection at 500 Hz but 0.6 s at 16 kHz — the protection would vanish exactly where it is needed most. |
| When full | **Drop oldest, never block** | Blocking would stall the library thread, which is the failure we are preventing. |
| Drops | **Counted and reported** | A silent gap in EEG data is a research-integrity problem. Somebody must be able to ask later whether a recording was complete and get a real answer. |

#### Where decoding happens

In `read()`, on the daemon's thread — **not** in the USB callback.

The callback runs inside the event loop. Work done there delays re-submission and eats the
32 ms budget directly. The callback copies bytes and returns; everything else waits.

### 4.6 Error handling strategy

#### The rule

**Exceptions before streaming starts. Status values during streaming.**

The two phases are genuinely different, which is what makes the line sharp:

| | Before streaming | During streaming |
|---|---|---|
| Threads | one | two |
| Failures are | setup problems, rare | routine, expected |
| Who must act | a human, before retrying | the daemon, immediately |
| Constructor involved | yes, and it cannot return a value | no |
| Crosses a thread boundary | no | **yes** — rules out exceptions |

#### Why exceptions are not "too slow" here

Worth recording, because the received wisdom is misleading.

When nothing throws, exceptions cost **zero** — modern compilers use side tables, so the
happy path has no extra branch. Throwing costs microseconds. So exceptions are cheap when
errors are rare and expensive when errors are normal.

The usual embedded objections do not apply: binary size matters at 256 KB of flash, not
512 MB of RAM; unpredictable unwind timing matters for hard real-time, and this is soft
real-time with a 32 ms budget.

The real reasons to keep exceptions out of the streaming path are the two in the table
above: they cannot cross a thread boundary, and some failures here are expected by the
protocol itself (`pwr_on` is retried three times, protocol §6; `check` mismatches are
normal in places, protocol §5.1).

#### Exception types

One base type deriving from `std::runtime_error`, so generic handlers still work.

| Exception | Raised when |
|---|---|
| `DeviceNotFound` | No Perun32 attached |
| `AccessDenied` | `LIBUSB_ERROR_ACCESS` — udev rule missing (protocol §1.6) |
| `UnsupportedDevice` | `bcdDevice` is not a known model (protocol §1.1) |
| `HandshakeFailed` | `VC_STATUS` wrong, or device never reaches `READY` (protocol §4.1) |
| `InvalidConfig` | Sampling rate not one of the six, unknown channel name |
| `UsageError` | Library called in the wrong order, e.g. `read()` before `start()` |

`UsageError` marks a bug in the daemon, not a runtime condition. It should never be caught.

#### Status values

Returned from `start()`, `stop()` and `read()`.

| Status | Meaning | Daemon's response |
|---|---|---|
| `Ok` | Samples returned | Push to LSL |
| `NoData` | Nothing ready yet | Loop again |
| `Disconnected` | Device gone from USB | Tear down, retry enumeration |
| `ProtocolError` | Device replied with something impossible | Stop, log loudly |
| `Stopped` | Streaming has ended | Exit the loop |

Five, and no more. Each maps to a different action. **If two statuses would make the daemon
behave identically, they should be one status.**

#### Dropped samples are not a status

When the queue overflows, `read()` still returns valid samples. That is `Ok`.

The drop count is therefore a **separate counter the daemon can query**, not a status
value. Folding it into the status would create "success, but also a problem", forcing the
daemon to check two things on every call.

The daemon polls that counter and logs it, which is what satisfies D-23.

#### Crossing the thread boundary

The USB thread **never throws**. When it sees the device disappear it stores `Disconnected`
in the device state and stops re-submitting transfers.

The next `read()` finds the stored status and returns it. The daemon learns about it on its
own thread, through an ordinary return value.

### 4.7 Public API shape

Everything here follows from earlier decisions: pimpl (D-14), no libusb types in public
headers (D-15), RAII (D-17), plain structs for data (D-18), exceptions before streaming and
statuses during (D-25).

#### Free function

**`enumerate()`** returns a list of `DeviceInfo`, one per Perun32 found. An empty list is
normal, not an error. It opens nothing, so it needs no permissions — `bcdDevice` comes from
the device descriptor, which is readable without opening.

It is a free function because devices must be listed before a `Device` exists, so it cannot
be a method on one.

#### Plain structs

| Struct | Holds |
|---|---|
| `DeviceInfo` | Bus number, device address, raw `bcdDevice`, model enum (`Old`, `A`, `B`, `C`, `D`) |
| `Config` | Sampling rate (plain `int`), mode (`Stream` / `Impedance`), channel names to keep, buffer size in seconds (D-22) |
| `StreamInfo` | Final channel names after selection and reordering, channel count, sampling rate, unit |
| `SampleBlock` | A block of samples: values as samples × channels row-major `float`, one timestamp per sample, plus impedance values when in impedance mode |

Rate is a plain `int`, not an enum, because it arrives from the config file as a number.
Invalid values raise `InvalidConfig`.

`StreamInfo` must be available **before** streaming starts — the daemon needs it to build
the LSL outlet's channel metadata.

#### Why `read()` returns a block, not one sample

At 16 kHz, one sample per call means 16000 calls per second, each with an allocation. The
legacy Python driver did exactly this, and protocol §17 records it as the main throughput
bottleneck that a C++ port removes.

The block's layout — samples × channels, row-major, `float32` — is exactly what LSL wants
for a chunk push (protocol §12.5). The daemon can hand it straight over with no copy and no
transpose.

#### The `Device` class

| Call | Does | Reports failure by |
|---|---|---|
| constructor | Opens, claims, handshakes, sends the config blob | **Throws** — `DeviceNotFound`, `AccessDenied`, `UnsupportedDevice`, `HandshakeFailed`, `InvalidConfig` |
| destructor | Runs the stop sequence, releases the interface, closes | Never fails visibly |
| `start()` | Selects the alt setting, submits transfers, starts the USB thread | **Status** |
| `read()` | Fills a caller-owned `SampleBlock` | **Status** |
| `stop()` | Stops the thread, sends `stop` and `pwr_off` | **Status** |
| `stream_info()` | Channel names, count, rate — for the LSL outlet | Cannot fail |
| `dropped_samples()` | Running count of discarded samples (D-28) | Cannot fail |

#### Two properties worth keeping

**`Config` is a constructor argument, not a `configure()` method.** This makes D-8
impossible to violate: no function exists that could change a live object's settings.
Reconfiguring means destroying the object and constructing a new one — which is what the
daemon does anyway (§4.2, step 10).

**The caller owns the `SampleBlock`.** The daemon creates one and reuses it every call; the
library refills it using the existing capacity. After the first few calls the streaming loop
performs no allocations at all, which is what a three-day process needs.

---

## 5. Decision log

Design choices and the reasoning behind them. Recorded so we do not re-argue settled
questions, and so a wrong call can be traced back to the assumption that caused it.

| # | Decision | Rationale | Date |
|---|---|---|---|
| D-1 | Protocol knowledge lives in `PERUN32_PROTOCOL.md`, build plan in this file. | Different lifetimes: the protocol is fixed by hardware, the plan changes as we build. | 2026-09-07 |
| D-2 | Settings split into **device-side** and **host-side**, and the split is dictated by the protocol, not by preference. Device-side: sampling rate, impedance mode — both selected by sending a `config_*` / `config_imp_*` blob (protocol §5.5-5.6). Host-side: channel subset, channel naming, ordering, scaling to microvolts — the device cannot filter channels (C-8), so selection is dropping columns in software before publishing. | The hardware exposes exactly two knobs. Everything else the user "configures" is presentation, applied after the samples arrive. | 2026-09-09 |
| D-3 | The program is a **userspace acquisition daemon**, not a kernel driver. It contains a device-driver *layer* that speaks the Perun32 protocol over libusb. | libusb reaches the device through the kernel's existing USB core and usbfs. No kernel module is written or installed. Consequences: no kernel privileges needed, a crash kills only this process, and scheduling is best-effort rather than real-time. | 2026-09-09 |
| D-4 | Three components: **device library**, **acquisition daemon**, **control agent**. The agent is network-facing; the daemon is not. | Isolates a days-long isochronous stream from network code and its failure modes. See §4.1. | 2026-09-09 |
| D-5 | The agent is written in **Lua**; library and daemon in C++. | Agent logic is glue and iterates often, so a scripting language suits it; the user is learning Lua. Language choice is free here because the agent-daemon interface is a config file plus process control, not an in-process API. | 2026-09-09 |
| D-6 | Acquisition settings reach the daemon through a **config file** written by the agent, not CLI arguments. | Reproducibility: a config can be archived alongside the recording, diffed, and replayed exactly. Testing is easier with fixture files than with argument permutations. Mitigation for the staleness risk is D-7. | 2026-09-09 |
| D-7 | The daemon logs its **full effective configuration** at startup. | A config file can be overwritten after a run starts, so the file alone is not evidence of what a recording used. The startup log in journald is that evidence. | 2026-09-09 |
| D-8 | Configuration is **immutable for the process lifetime**. Reconfiguring means stop, rewrite, start. | Sampling rate cannot change without stopping the ADC anyway (C-9). Immutability removes a whole class of concurrency bugs from a process that must run for days. | 2026-09-09 |
| D-9 | Transport between UI and agent starts as **SSH invoking a script**; MQTT or plain TCP later. | Zero new code and authentication already solved, so it cannot block development. Deferring costs nothing because no C++ depends on the transport (D-4). | 2026-09-09 |
| D-10 | The daemon has **modes** rather than runtime-settable options: `stream`, `impedance`, `info`. | Impedance checking is a different job with different output, not a toggle on the streaming path. Keeping it a separate mode keeps the streaming code simple. | 2026-09-09 |
| D-11 | Names: **`libperun32`** (device library), **`perun32-lsl`** (acquisition daemon), **`perun32-agent`** (control agent). | Named after the device, not after "EEG" — a second amplifier later would make a generic name meaningless. `perun32-lsl` states device and output together. `-agent` rather than `-ctl` because it is a resident supervisor, not a command-line client. | 2026-09-10 |
| D-12 | The operator may choose **any** of the six sampling rates per recording. | No fixed rate; the UI exposes the choice. Note the Wi-Fi cost at 16 kHz (Risk-1). | 2026-09-10 |
| D-13 | `libperun32` is a **static** library. `libusb` stays dynamically linked. | Only one program links it, so a shared library costs an install step and a version-mismatch risk while sharing nothing. Static gives one binary to copy to the Pi. Keeping libusb dynamic also avoids the LGPL relink obligation, though Yggdrasil is open academic work so this is not binding. | 2026-09-10 |
| D-14 | Public API uses **pimpl**, not pure virtual interfaces. | Virtual dispatch exists to choose behaviour at runtime. There is one device, no plugins, and no second implementation. Pimpl hides the implementation just as well with no vtable. An amplifier abstraction, if ever needed, belongs in the daemon rather than inside this library. | 2026-09-10 |
| D-15 | **No libusb type may appear in a public header.** | If a libusb type is visible in `include/perun32/`, the daemon must compile against libusb headers, and the boundary is gone. This rule is the practical test of D-14. | 2026-09-10 |
| D-16 | Transport code and transform code are separate. Transform code (packet decode, scaling, timestamp reconstruction, impedance maths) touches no device state. | It can then be tested with plain byte arrays and no hardware attached. This replaces the usual reason for injecting mock interfaces. | 2026-09-10 |
| D-17 | **RAII, not `create`/`destroy` function pairs.** Constructors take resources, destructors release them. | A `create`/`destroy` pair only makes sense across a C ABI, and the daemon is C++. RAII also releases correctly on error paths, which is what stops a multi-day process leaking handles. | 2026-09-10 |
| D-18 | **Data without behaviour stays a plain struct.** No descriptor classes, no inheritance for data. | A class earns its place by owning a resource or doing a job; descriptors do neither. Descriptors are read once at open, the few needed numbers are copied into `Topology`, and the libusb structures are discarded. | 2026-09-10 |
| D-19 | Apply **SRP and DIP** from SOLID; skip OCP, LSP and ISP for now. | The last three govern polymorphism, and this library has one implementation by design (D-14). Forcing them would reintroduce the abstraction we rejected. SRP gives one job per piece; DIP keeps decode code independent of transport. | 2026-09-10 |
| D-20 | **Two threads: one owned by the library (USB event loop), one owned by the daemon.** No third thread for decoding. | Threads solve blocking, not arithmetic. Decoding costs under 1% of a core even at 16 kHz and never blocks. A third thread would add a queue and more locks for no gain. See §4.5. | 2026-09-10 |
| D-21 | The **library owns the USB thread**, not the daemon. | If the daemon ran the event loop it would have to call `libusb_handle_events()` itself, which means including libusb headers — breaking D-15. | 2026-09-10 |
| D-22 | Queue holds **raw bytes**, is **bounded**, and its capacity is expressed **in seconds** of data. | Raw is 112 bytes per sample against 264 decoded. A fixed sample count would give 20 s of protection at 500 Hz but 0.6 s at 16 kHz, removing the protection at the rate that needs it most. | 2026-09-10 |
| D-23 | When the queue is full, **drop the oldest and never block**. Every drop is counted and reported to the daemon. | Blocking would stall the USB thread, which is the exact failure being prevented. Silent gaps in EEG data are a research-integrity problem, so the count must reach the logs. | 2026-09-10 |
| D-24 | **Decoding happens in `read()` on the daemon's thread**, never inside the USB callback. | The callback runs inside the event loop; work there delays transfer re-submission and spends the 32 ms slack directly. | 2026-09-10 |
| D-25 | **Exceptions before streaming, status values during streaming.** | Setup failures are rare, need a human, and happen in a constructor that cannot return a value. Streaming failures are routine, must be switched on by the daemon, and must cross a thread boundary — which exceptions cannot do. See §4.6. | 2026-09-10 |
| D-26 | Exception types: `DeviceNotFound`, `AccessDenied`, `UnsupportedDevice`, `HandshakeFailed`, `InvalidConfig`, `UsageError`. One base deriving from `std::runtime_error`. | Each names a distinct thing a human must fix. `UsageError` marks a daemon bug and should never be caught. | 2026-09-10 |
| D-27 | Status values: `Ok`, `NoData`, `Disconnected`, `ProtocolError`, `Stopped`. Five only. | Each maps to a different daemon action. If two statuses would produce identical behaviour they should be merged. | 2026-09-10 |
| D-28 | **Dropped samples are a counter, not a status.** `read()` still returns `Ok` when drops have occurred. | The returned samples are valid. Folding drops into the status would create "success with a problem" and force the daemon to check two things per call. | 2026-09-10 |
| D-29 | The USB thread never throws. It stores a status in device state; the next `read()` returns it. | An exception cannot cross a thread boundary, and this keeps a single reporting path for everything that happens while streaming. | 2026-09-10 |
| D-30 | `read()` returns a **block** of samples into a caller-owned `SampleBlock`, not one sample per call. | 16000 calls per second with an allocation each is the bottleneck protocol §17 records in the legacy driver. Caller ownership means no allocations in the streaming loop after warm-up. | 2026-09-10 |
| D-31 | `SampleBlock` stores values as **samples × channels, row-major `float32`**. | Exactly the layout LSL wants for a chunk push (protocol §12.5), so the daemon hands it over with no copy and no transpose. | 2026-09-10 |
| D-32 | `Config` is a **constructor argument**, never a `configure()` method. | Makes D-8 impossible to violate: no function exists that could change a live object's settings. Reconfiguring means constructing a new object, which is what the daemon already does. | 2026-09-10 |

---

## 6. Work breakdown

### Phase 0 — Device access *(done)*

- [x] libusb init, device enumeration
- [x] Match device by VID/PID
- [x] Open device handle
- [x] Linux permissions via udev rule (protocol §1.6)
- [x] Walk configuration → interface → alt setting → endpoint descriptors
- [x] Verify endpoint layout against protocol §3 on real hardware
- [ ] Read and report `bcdDevice`, resolve hardware revision (protocol §1.1)

### Phase 1 — Interface ownership

- [ ] Detach kernel driver on interface 0, tolerating "nothing attached"
- [ ] Claim interface 0
- [ ] Select alt setting 0 (idle)
- [ ] Release and close cleanly on every exit path

### Phase 2 — Handshake

- [ ] `VC_STATUS` control transfer (`0xC0 0xB0`), validate 9-byte reply (protocol §4.1)
- [ ] Poll `STARTUP` → `READY` with backoff
- [ ] Select alt setting 1 (command channel)
- [ ] Send `check` sequence, verify masked response (protocol §5.4)

### Phase 3 — Command channel

- [ ] `CtrlSeq` representation: `data_out`, `data_in`, `data_in_mask`, `length`
- [ ] Bulk write to `0x06` / bulk read from `0x88`, masked compare (protocol §5.1)
- [ ] Port the 19 control sequences byte-exact (protocol §5.4-5.6)
- [ ] ADC power-on with retry and alt-bounce recovery (protocol §6)
- [ ] `get_time` clock handshake (protocol §7.2)

### Phase 4 — Streaming

- [ ] Isochronous transfer ring, 8 × 32 × 450 B (protocol §3.5)
- [ ] Start sequence: `init` → `stop` → `config` → `get_time` → `start` → alt select
- [ ] Packet reassembly and 112-byte sample decode (protocol §8)
- [ ] Timestamp reconstruction with 24-bit wrap handling (protocol §9.2)
- [ ] Stop sequence and teardown (protocol §7)

### Phase 5 — Signal semantics

- [ ] Channel map per hardware revision (protocol §10.2, §10.3)
- [ ] Scaling to microvolts (protocol §10.1)
- [ ] Event/trigger byte decode (protocol §8.3)
- [ ] Impedance mode and calculation (protocol §11)

### Phase 6 — Output

- [ ] *(to be decided — LSL is the presumed target, see requirements)*

---

## 7. Open questions

Things that need an answer before the affected part can be built.

| # | Question | Blocks | Status |
|---|---|---|---|
| Q-1 | Which hardware revision is this board (`bcdDevice`)? | Phase 5 channel map | **deferred** — read it when Phase 5 starts, not a planning blocker |
| Q-2 | What sampling rate will recordings use? | Phase 4, Phase 6 | **answered** — any of the six. The operator chooses per recording. See Risk-1 for the Wi-Fi cost at 16 kHz |
| Q-3 | What happens across a battery change? | recovery design | **deferred** — see Risk-3, decide in a later session |
| Q-4 | Names for the three components | file layout, build targets | **answered** — `libperun32`, `perun32-lsl`, `perun32-agent` |
| Q-5 | Is the agent Perun32-specific or a per-Pi supervisor? | agent naming and design | **answered** — Perun32 only |
| Q-6 | Does every non-empty iso packet hold whole 112-byte frames only? The parser now assumes it and drops any packet that breaks it (counted in `partial_packets_`). Needs a hardware log of `actual_length % 112` per packet at 500 Hz and 16 kHz, plus the `partial_packets_` count after a long run. | trust in the dropped-packet rule | **open** — check on hardware later |

### 7.1 Risks

| # | Risk | Detail |
|---|---|---|
| Risk-1 | **Wi-Fi bandwidth at high sampling rates.** 33 channels × 4-byte float: ~66 KB/s at 500 Hz, but ~2.1 MB/s (≈17 Mbit/s) at 16 kHz. Sustained 24/7 over 2.4 GHz Wi-Fi on a Pi Zero 2 W is demanding. Channel subsetting (R-4) reduces this proportionally. | C-7, Q-2 |
| Risk-2 | **Multi-day uptime.** Any leak, unbounded buffer, or fd left open eventually kills a run that has already collected days of data. Bounded memory is a correctness requirement here, not an optimisation. | R-6 |
| Risk-3 | **Battery changes power down the whole Pi, not just the amplifier.** The battery feeds the Pi Zero 2 W. When it is swapped, the agent and the daemon both die, and that part of the EEG recording is lost. So this is not USB reconnect handling — it is a full system restart. Needs auto-start on boot and a rule for whether recording resumes on its own or waits for the operator. Deferred to a later session. | R-6, Q-3 |
| Risk-4 | **Clock drift over days.** The device timestamp is a 24-bit microsecond counter that wraps every 16.777 s, and its crystal drifts against host time. The legacy stack ran a linear-regression correction with a 200 s fit window for exactly this reason. | protocol §9.2, §9.3 |

---

## 8. Known hardware unknowns

Carried over from protocol §19 — genuinely unresolved, may need experiments on hardware.

- Which nibble replica the device latches for the five malformed config bytes
  (protocol §5.8). Ship byte-exact, verify by register readback.
- Meaning of control opcode `0x63` in `check`, and the `0xfe`-masked status bit.
- Whether the two SPI targets drive 2-chip daisy chains (inferred, not proven).
- Why `PERUNAMP_GAIN` implies 0.43 V full scale while `CHnSET` says PGA gain 12.
