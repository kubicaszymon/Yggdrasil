# Perun32 EEG Amplifier — Reverse-Engineered Protocol Reference

**Purpose.** There is no vendor documentation for the Perun32 amplifier. This file is the
reconstructed specification, derived exclusively from the legacy implementation in
`perun_lsl_driver_OLD/`. It exists so a C++/libusb driver can be written without
re-reading the legacy tree.

**Evidence rule.** Every factual claim carries a `file:line` citation into
`perun_lsl_driver_OLD/`. Deductions rather than direct readings are marked **(inferred)**.

**Path abbreviations** (all relative to `perun_lsl_driver_OLD/`):

| Short | Full path |
|---|---|
| `device.py` | `braintech-drivers-perun32/braintech/drivers/perun32/device.py` |
| `amplifier.py` | `braintech-drivers-perun32/braintech/drivers/perun32/amplifier.py` |
| `ctrl_seq.py` | `braintech-drivers-perun32/braintech/drivers/perun32/ctrl_seq.py` |
| `channels_table.py` | `braintech-drivers-perun32/braintech/drivers/perun32/perun32_versions_channels_table.py` |
| `imp_bandwidth.py` | `braintech-drivers-perun32/braintech/drivers/perun32/perun_impedance_signal_bandwith_matching.py` |
| `perun32_peer.py` / `.ini` | `braintech-drivers-perun32/braintech/drivers/perun32/perun32_peer.*` |
| `install.py` | `braintech-drivers-perun32/braintech/drivers/perun32/install.py` |
| `eeg_demo.cc` | `braintech-drivers-perun32/eeg_demo/eeg_demo.cc` |
| `ctrl_seq.h` | `braintech-drivers-perun32/eeg_demo/ctrl_seq.h` |
| `usb_api.h` | `braintech-drivers-perun32/eeg_demo/usb_api.h` |
| `eeg_load.cc` | `braintech-drivers-perun32/eeg_load/eeg_load.cc` |
| `ts_correcter.py` | `braintech-drivers-perun8/braintech/drivers/perun8/perun_timestamp_correcter.py` |
| `99-perun32.rules` | `braintech-drivers-perun32/braintech/drivers/perun32/bin/99-perun32.rules` |
| `obci_to_lsl.py` | `braintech_obci_experiment/braintech/obci/experiment/driver_utils/obci_to_lsl_streamer.py` |
| `driver_discovery.py` | `braintech_obci_experiment/braintech/obci/experiment/driver_utils/driver_discovery.py` |
| `Perun32v1.inf` / `v2` | `svarog-streamer-development/resources/Perun32_driver/Perun32v{1,2}_driver.inf` |

The legacy tree contains the complete original driver: the Python USB layer
(`device.py`), the raw control byte tables (`ctrl_seq.py`, 950 lines; `ctrl_seq.h`, 929
lines), and two C++ libusb reference programs (`eeg_demo.cc`, `eeg_load.cc`). That is
effectively the missing vendor documentation.

---

## 1. Device identity

### 1.1 The (VID, PID, bcdDevice) triple

The legacy driver identifies hardware by a **three-element key**, not VID/PID alone —
`device.py:38-44`:

```python
# VID, PID, bcD
PERUN_VERSION_TABLE = {(0x04b4, 0x8613, 0xEE00): 'old',
                       (0x16D0, 0x0FAB, 0x01A0): 'a',
                       (0x16D0, 0x0FAB, 0x01B0): 'b',
                       (0x16D0, 0x0FAB, 0x01C0): 'c',
                       (0x16D0, 0x0FAB, 0x01D0): 'd',
                       }
```

| idVendor | idProduct | bcdDevice | model | ExG | AUX | GSR |
|---|---|---|---|---|---|---|
| `0x04B4` | `0x8613` | `0xEE00` | `old` | 24 | 8 | no |
| `0x16D0` | `0x0FAB` | `0x01A0` | `a` | 23 | 7 | yes |
| `0x16D0` | `0x0FAB` | `0x01B0` | `b` | 24 | 7 | yes |
| `0x16D0` | `0x0FAB` | `0x01C0` | `c` | 24 | 8 | no |
| `0x16D0` | `0x0FAB` | `0x01D0` | `d` | 24 | 8 | no |

(channel counts: `channels_table.py:10, 41, 80, 119, 150`)

The model string selects both the channel description table (§9) and the channel
reindexing map (§10). Enumeration filters on this dict — `device.py:154-161`.

**Exactly two VID/PID pairs exist tree-wide**: `04B4:8613` and `16D0:0FAB`. Exhaustive
grep for `idVendor|idProduct|VENDOR_ID|PRODUCT_ID|VID_|PID_` found no others.

### 1.2 DEAD CODE — do not copy

`device.py:127-129`:

```python
class PerunAmp32Device:
    VENDOR_ID = 0x04b4
    PRODUCT_ID = 0x8613
```

These two constants are **referenced nowhere else in the package**. The live path is
`find_devices()` using `PERUN_VERSION_TABLE` exclusively. A rewrite that hardcodes
`0x04b4/0x8613` from these will see **no modern amplifier at all**.

### 1.3 `04B4:8613` is the Cypress FX2 default ID

Both C++ programs name the constants `CYP_VID`/`CYP_PID` — `eeg_load.cc:227-230`,
`eeg_demo.cc:583-586`:

```c
enum { CYP_VID = 0x04b4, CYP_PID = 0x8613, };
```

`0x04B4` is Cypress Semiconductor; `0x8613` is the stock EZ-USB FX2/FX2LP "no EEPROM"
default PID **(inferred from the ID itself, strongly supported by `eeg_load.cc` being a
textbook FX2 loader)**.

**Caveat.** `04B4:8613` is *not* purely a pre-firmware ID. `eeg_demo.cc` — the full
streaming demo — also matches on it (`eeg_demo.cc:584-585, 616`), and
`PERUN_VERSION_TABLE` maps `04b4:8613:0xEE00` to a fully working model `'old'` with a
complete channel description. **(inferred)** Best reading: early "old" units stayed on
Cypress default IDs; later revisions a/b/c/d got the proper `16D0:0FAB` identity and
distinguish revisions via `bcdDevice`.

`0x16D0` is the MCS Electronics shared VID pool **(inferred from the ID; not stated
anywhere in the tree)**.

**Hardware currently in hand** enumerates as `16d0:0fab` — i.e. revision a/b/c/d, not
`'old'`. Read its `bcdDevice` to pick the right row.

### 1.4 Amplifier id string

`device.py:393-394`:

```python
def __str__(self):
    return "Perun32 %s" % self._device.getDeviceAddress()
```

So an id looks like `"Perun32 7"`, where `7` is `libusb_get_device_address()`. **Not
stable across replug**, and it omits the bus number, so two amps on different buses with
the same address collide **(inferred)**.

### 1.5 Single-instance lock

`device.py:176-185` wraps each device in `SingleProcessApplication('perun32', <device
address>)`, and `find_devices()` only yields devices whose lock is free
(`device.py:160-161`). This is a host-side mutex, not a device feature. A rewrite must
expect the legacy Python stack to hold such a lock, and must not read an "invisible"
device as absent **(inferred)**.

### 1.6 Linux udev

`99-perun32.rules:1-2`:

```
ATTRS{idVendor}=="04b4", ATTRS{idProduct}=="8613", MODE="0666", NAME="perun32_%n"
ATTRS{idVendor}=="16d0", ATTRS{idProduct}=="0fab", MODE="0666", NAME="perun32_%n"
```

Installed to `/etc/udev/rules.d/` by `install.py:7-9`. Apt dependency `libusb-1.0-0` —
`install.py:10-12`.

### 1.7 Windows driver: libusbK

Both `.inf` files are UTF-16LE. Kernel driver is **libusbK** — not WinUSB, not libusb0
(`Perun32v1.inf:20-24`, `:88-100`; identical in v2):

```
Class     = "libusbK Usb Devices"
ClassGuid = {ECFB0CFD-74C4-4f52-BBF7-343461CD72AC}
Addservice= libusbK,2,LUsbK_AddService
ServiceBinary = %12%\libusbK.sys
KmdfLibraryVersion = 1.9
```

`libusb0.dll` also ships but only as libusbK's libusb0-API emulation shim
(`Perun32v1.inf:137-147`); the registered kernel service is `libusbK`.

Device interface GUID — **identical in v1 and v2**, `Perun32v1.inf:16` and
`Perun32v2.inf:16`:

```
DeviceGUID = "{C948C1F3-8E37-9553-4B27-4F91CF750F8F}"
```

Hardware IDs — exactly two strings (`Perun32v1.inf:15`, `Perun32v2.inf:15`, expanded at
`:40-48` in both):

```
USB\VID_04B4&PID_8613
USB\VID_16D0&PID_0FAB
```

**Two critical negatives:**

- **No `&MI_nn`** in any hardware ID ⇒ libusbK binds the *whole device*. The Perun32 is a
  **non-composite, single-function USB device**. Corroborated by the driver only ever
  claiming interface 0.
- **No `&REV_`** ⇒ the `.inf` does not discriminate a/b/c/d. All four `16D0:0FAB`
  revisions install the same package; revision selection is userspace-only via
  `bcdDevice`.

Selective suspend is fully disabled — `Perun32v1.inf:63-85` (`DeviceIdleEnabled=0`,
`SystemWakeEnabled=0`, etc.).

libusb-1.0 has a libusbK backend on Windows, so a straight libusb-1.0 port works without
re-binding to WinUSB **(inferred)**.

**No macOS support**: `svarog-streamer-development/apps/mac_requirements_to_freeze.txt:6-8`
comments out the Perun32 package with `# no perun 32 support on mac:`. **(inferred)**
macOS restricts isochronous USB access without a kext/DriverKit extension.

---

## 2. Firmware loading (`eeg_load`) — WHEN IT IS NEEDED

**Bottom line: the runtime driver does NOT load firmware.** `eeg_load` is a separate
one-time factory/service programmer that writes the device's **non-volatile I²C boot
EEPROM**. A working unit already contains this content. Keep it out of the normal driver
path.

`eeg_load.cc` targets *only* `0x04b4:0x8613` (`eeg_load.cc:227-230, 262`). It contains no
reference to `0x16D0:0x0FAB`, so revisions a/b/c/d are not serviced by it.

### 2.1 The three stages

| Stage | Embedded array | Target address | Vendor request | Size |
|---|---|---|---|---|
| 1 | `stage_1_data`, `eeg_load.cc:65-67` | 8051 RAM `0x0000` | `0xA0` (FX2 hardware "Firmware Load") | 2704 B |
| 2 | `stage_2_data`, `eeg_load.cc:155-157` | 24-bit `0x540000` | `0xA2` (served by stage-1 firmware) | 133 951 B |
| 3 | `stage_3_data`, `eeg_load.cc:159-161` | 24-bit `0x510000` | `0xA2` | 3 211 B |

Order — `eeg_load.cc:185-209`: stage 1 → one status poll → stage 2 → stage 3.

Stage files are **not** binaries: ASCII `0xNN,` CSV fragments `#include`d directly into C
array initialisers (`eeg_load.cc:65-67, 155-161`). No runtime file I/O. Verified: `file
eeg_stage_1` → `CSV ASCII text`; decoded element counts 2704 / 133 951 / 3211.

### 2.2 Loader control transfers

**`0xA0` — RAM read/write** (`eeg_load.cc:10-29`):

```
bmRequestType = 0x40 (write) / 0xC0 (read)      eeg_load.cc:19
bRequest      = 0xA0                            eeg_load.cc:19
wValue        = byte address in FX2 space       eeg_load.cc:20
wIndex        = 0                               eeg_load.cc:20
chunk cap     = 0x1000 (4096 B), looped         eeg_load.cc:14,16-17,26
timeout       = 100 ms                          eeg_load.cc:12
```

**`0xAA` — status / busy poll** (`eeg_load.cc:31-58`):

```
bmRequestType = 0xC0, bRequest = 0xAA           eeg_load.cc:37
wValue = 0x0055, wIndex = 0                     eeg_load.cc:38
host buffer 32 B, response must be exactly 8 B  eeg_load.cc:35,41-44
timeout = 10 ms                                 eeg_load.cc:33
require buf[0] == 0x1D and buf[1] == 0x00       eeg_load.cc:46-52
buf[2] || buf[3] != 0  =>  error latch          eeg_load.cc:54-55
```

`0x1D` is **(inferred)** a stage-1 firmware signature; `buf[2..3]` **(inferred)** a 16-bit
write/verify error counter. `buf[4..7]` transferred but never examined.

**`0xA2` — programming write** (`eeg_load.cc:123-126`):

```
bmRequestType = 0x40, bRequest = 0xA2           eeg_load.cc:124
wValue = addr & 0xFFFF, wIndex = addr >> 16     eeg_load.cc:125
CHUNK_SIZE = 0x400 (1024 B)                     eeg_load.cc:106,120-121
timeout = 10000 ms                              eeg_load.cc:107
status poll after EVERY chunk                   eeg_load.cc:133-134
whole pass retried up to 4x                     eeg_load.cc:144-153
```

**CPU reset register** — `set_flag()` writes 1 byte to `0xE600` (FX2 `CPUCS`, bit 0 =
`8051RES`), `eeg_load.cc:60-63`. `set_flag(1)` holds the 8051 (`:77`), `set_flag(0)`
releases it (`:92`).

### 2.3 Full loader wire sequence

```
open 04B4:8613                                               eeg_load.cc:214
--- stage 1, up to 3 retries ---------------------------     eeg_load.cc:73
  CTRL 0x40 0xA0 wValue=0xE600 wIndex=0 len=1 data=[0x01]    eeg_load.cc:62,77
  CTRL 0x40 0xA0 wValue=0x0000 wIndex=0 len=2704 data=stage1 eeg_load.cc:80
  CTRL 0xC0 0xA0 wValue=0x0000 wIndex=0 len=2704 -> readback eeg_load.cc:84
  memcmp must match                                          eeg_load.cc:87
  CTRL 0x40 0xA0 wValue=0xE600 wIndex=0 len=1 data=[0x00]    eeg_load.cc:92
--- one status poll ------------------------------------     eeg_load.cc:194
  CTRL 0xC0 0xAA wValue=0x0055 wIndex=0 -> exactly 8 bytes
--- stage 2, up to 4 retries ---------------------------     eeg_load.cc:170
  addr = 0x540000, 133951 bytes in 1024-byte chunks:
    CTRL 0x40 0xA2 wValue=addr&0xFFFF wIndex=addr>>16 len<=1024
    CTRL 0xC0 0xAA wValue=0x0055 ...   ; buf[2]||buf[3] -> fail
    addr += len
--- stage 3, up to 4 retries ---------------------------     eeg_load.cc:175
  same, addr = 0x510000, 3211 bytes
  ON TOTAL FAILURE: write single byte 0xFF to 0x510000       eeg_load.cc:179-181
close                                                        eeg_load.cc:222
```

Stage 2 base `0x540000` is 64 KiB-aligned and 1024 divides 64 KiB, so **no chunk ever
straddles a `wIndex` boundary**. Preserve that property.

**Brick guard.** The `0xFF` write on stage-3 failure invalidates the EEPROM boot
signature so the FX2 falls back to ROM defaults rather than booting a half-written image,
keeping the unit re-flashable (`eeg_load.cc:178-181`). Replicate this.

**No delays exist anywhere in `eeg_load.cc`** — grep-verified: no `sleep`, `delay`,
`nanosleep`, or `Sleep(`. It relies purely on retry loops. A rewrite should add an
explicit settle plus poll-retry after releasing `CPUCS`.

### 2.4 Address layout — I²C EEPROM (inferred, high confidence)

The high address byte is an **I²C slave address**, not a linear address. `0x51` is the
canonical FX2/FX2LP "large EEPROM" boot address; `0x54`/`0x55`/`0x56` are three
consecutive 64 KiB blocks of a second, larger EEPROM. This explains the 24-bit
`wValue`/`wIndex` split and the per-chunk busy poll (EEPROM page-write cycle time).

`eeg_stage_3` decodes **perfectly as a Cypress "C2" boot-EEPROM image**: header
`sig=0xC2 VID=04B4 PID=8613 DID=0010 cfg=0x41`, then 8 records consuming exactly 3211
bytes with zero trailing slack, the last writing `0x00` to `0xE600` to start the 8051.
Conclusive.

`eeg_stage_1` is a raw 8051 code image with no header: head `02 00 06` = `LJMP 0x0006`
(reset vector), `75 81 2d` = `MOV SP,#0x2D`; tail ends in `22` (`RET`).

`eeg_stage_2` is an opaque 133 951-byte blob. Byte histogram is 44.8 % zero, with byte
values repeated in runs of exactly 4 or 8 — characteristic of an **FPGA/CPLD
configuration bitstream (inferred, medium confidence)**, not 8051 or ARM code. Known FPGA
sync words (Xilinx `AA 99 55 66`, bit-reversed `55 99 AA 66`, Lattice iCE40
`7E AA 99 7E`) were searched for and **not** found. Treat as an opaque byte-copied blob.
Payload ends at file offset `0x20AF5`, padded with 74 × `0xFF`.

**(inferred)** This bitstream is what the device loads at boot, which is why the runtime
must wait for `VC_ST_STARTUP` → `VC_ST_READY` (§4.1).

### 2.5 VID/PID does NOT change after loading

The USB device descriptor embedded in `eeg_stage_3` at 8051 address `0x0080` declares
`idVendor = 0x04B4`, `idProduct = 0x8613`, **`bcdDevice = 0xEE00`**. Loading changes only
`bcdDevice`, matching `device.py:39`.

`eeg_load.cc:262` matches on VID+PID alone and prints `bcdDevice` (`:265`) without
comparing it — it will happily re-flash an already-programmed unit. Gate on
`bcdDevice != 0xEE00` if ever reimplemented.

---

## 3. USB topology — the most important section

All values are quadruple-confirmed: declared in `usb_api.h`, used in `eeg_demo.cc`,
mirrored in `device.py`, **and** independently recovered from the USB descriptor set
decoded out of `eeg_stage_3` (§2.4).

### 3.1 Configuration and interface

One configuration: `bNumConfigurations = 1`, `bConfigurationValue = 1`, `bmAttributes
0x80` (bus-powered), `bMaxPower = 0xC8` → **400 mA**. Device class/subclass/protocol all
`0xFF` (vendor-specific), `bcdUSB 0x0200`, EP0 max packet 64.

**`libusb_set_configuration` is never called** by either the C++ demo or the Python
driver — the kernel default is already correct.

Interface number **0** — `usb_api.h:8`, `device.py:35` (`USB_IFC_ID = 0`).

### 3.2 Alternate settings

| Alt | Constant | Endpoints | Purpose |
|---|---|---|---|
| 0 | `USB_ALT_OFF` (`usb_api.h:12`, `device.py:49`) | **none** | idle / zero bandwidth |
| 1 | `USB_ALT_CTRL` (`usb_api.h:13`, `device.py:50`) | bulk `0x06` OUT 512, bulk `0x88` IN 512 | command channel |
| 2 | *(unnamed, never used)* | + bulk `0x82` IN 512 | unused by all code in the tree |
| 3 | `USB_ALT_ISO_1` (`usb_api.h:14`, `device.py:51`) | + **iso `0x82` IN, 450 B, bInterval 1** | 16 kHz only (one packet per 125 µs microframe) |
| 4 | `USB_ALT_ISO_2` (`usb_api.h:15`, `device.py:52`) | + **iso `0x82` IN, 450 B, bInterval 2** | all other rates (per 250 µs) |

### 3.3 Endpoints

```
EP_C_OUT  0x06   BULK OUT, wMaxPacketSize 512   usb_api.h:19, device.py:56
EP_C_IN   0x88   BULK IN,  wMaxPacketSize 512   usb_api.h:20, device.py:57
EP_D_IN   0x82   ISO  IN,  wMaxPacketSize 450   usb_api.h:21, device.py:58
```

`EP_D_IN` (`0x82`) is **bulk** in alt 2 but **isochronous** in alts 3 and 4. The driver
only ever uses it isochronously. 450 is not a power of two and is set explicitly via
`libusb_set_iso_packet_lengths(transfer, 450)` — `eeg_demo.cc:300`.

### 3.4 Packet lengths and timeouts

```
PKT_LEN_CTRL = 0x200 (512)   usb_api.h:25, device.py:62   ctrl bulk RX buffer size
PKT_LEN_ISO  = 450           usb_api.h:26, device.py:63   iso packet length
usb_timeout  = 50 ms         eeg_demo.cc:55, device.py:130 (DEFAULT_TIMEOUT)
iso timeout  = 100 ms        eeg_demo.cc:280, device.py:135 (ISO_TIMEOUT)
```

`eeg_demo.cc:60-61` asserts `ctrl_seq.length < PKT_LEN_CTRL` and
`rx_buf_len >= PKT_LEN_CTRL`.

### 3.5 Isochronous ring geometry

**8 transfers × 32 packets × 450 bytes** = 14 400 B per transfer.

- C++: `pkt_num = 32`, `buf_num = 8`, `timeout = 100` — `eeg_demo.cc:276-281`
- Python: `ISO_TRANSFERS = 8`, `ISO_BUFFERS = 32`, `ISO_TIMEOUT = 100` —
  `device.py:133-135` (names reversed relative to C++; geometry identical)

Python submission — `device.py:299-309`:

```python
pkt_num = self.ISO_BUFFERS          # 32
pkt_len = PKT_LEN.ISO               # 450
data_buf_size = pkt_num * pkt_len   # 14400
for i in range(self.ISO_TRANSFERS): # 8
    transfer = self._handle.getTransfer(pkt_num)
    transfer.setIsochronous(ENDPOINT.EP_D_IN, data_buf_size, self._data_received, 0, self.ISO_TIMEOUT)
    transfer.submit()
```

C++ equivalent — `eeg_demo.cc:299-300`:

```c
libusb_fill_iso_transfer(transfer, dev_handle, EP_D_IN, buf, 32*450, 32, cb, 0, 100);
libusb_set_iso_packet_lengths(transfer, 450);
```

---

## 4. Device open sequence

`device.py:198-218`, `eeg_demo.cc:109-134, 531-556`:

```
1. libusb_open(dev)                                device.py:205,    eeg_demo.cc:113
2. libusb_detach_kernel_driver(handle, 0)          device.py:207,    eeg_demo.cc:118
      failure IGNORED (Python catches USBError and passes, device.py:208-209;
      C++ only prints, eeg_demo.cc:119-121)
3. libusb_claim_interface(handle, 0)               device.py:210,    eeg_demo.cc:122
      failure FATAL
4. set_interface_alt_setting(0, ALT_OFF=0)         device.py:211,    eeg_demo.cc:568
5. poll VC_STATUS until READY                      device.py:214-215, eeg_demo.cc:533-543
      Python sleeps 300 ms between polls; C++ sleeps 500 ms
6. set_interface_alt_setting(0, ALT_CTRL=1)        device.py:216,    eeg_demo.cc:545
7. ctrl_out_in(ctrl_seq.check)                     device.py:217,    eeg_demo.cc:549
```

### 4.1 `VC_STATUS` — the only runtime control transfer

`device.py:250-258`, `eeg_demo.cc:136-175`:

```
bmRequestType = 0xC0, bRequest = 0xB0 (VC_STATUS)  usb_api.h:30, device.py:66,251
wValue = 0, wIndex = 0                             device.py:251
host buffer 32 B (C++) / 20 B (Python)             eeg_demo.cc:138, device.py:251
response length must be exactly 9                  usb_api.h:37 (VC_STATUS_LEN), device.py:73
timeout 50 ms
```

Validation:

```
status[0] must == 0x10   (VC_ST_VERSION)   usb_api.h:35, device.py:70,254
status[1] == 0xA5        (VC_ST_READY)     usb_api.h:36, device.py:71, eeg_demo.cc:159
status[1] == 0x51        (VC_ST_STARTUP)   usb_api.h:37, device.py:72, eeg_demo.cc:164
anything else -> error
```

Bytes `status[2..8]` are transferred but never examined by either implementation.

---

## 5. Command channel — the `ctrl_seq` mechanism

A control sequence is a triple: `data_out` (bytes to send), `data_in` (expected response
bytes), `data_in_mask` (which bits of the response to check). Python namedtuple —
`ctrl_seq.py:10`:

```python
CtrlSeq = namedtuple('CtrlSeq', 'data_out,data_in,data_in_mask,length')
```

`ctrl_seq.py:6-9` records that the Python file was mechanically regex-generated from
`eeg_demo/ctrl_seq.h` — **the C header is the source of truth**.

### 5.1 Transaction

`device.py:222-236`, `eeg_demo.cc:58-90`:

```
1. BULK WRITE to EP 0x06, buffer = ctrl_seq.data_out, length = ctrl_seq.length,
   timeout 50 ms.  Short write is an error.        device.py:224-227, eeg_demo.cc:65
2. BULK READ from EP 0x88, buffer size 512, timeout 50 ms.
   Python treats USBErrorTimeout as NON-FATAL and uses ex.received
   (partial data) as the response.                 device.py:229-231
3. Verify: response length must equal ctrl_seq.length; then for each byte
   (got & mask) must == exp; abort after 10 mismatches.
                                                   device.py:238-248, eeg_demo.cc:32-51
```

The masked comparison means responses carry both fixed and don't-care fields. The demo
explicitly expects `ctrl_seq_check` to mismatch in some contexts —
`eeg_demo.cc:304, 383` print `"status check, mismatch expected"`.

### 5.2 Sequence inventory

Every sequence, with its length and definition lines in `ctrl_seq.py`:

| Sequence | Length | `ctrl_seq.py` lines | Used at |
|---|---|---|---|
| `check` | 6 | `:12, :27` | `device.py:217, 265`, `eeg_demo.cc:305, 384, 518, 549` |
| `get_time` | 7 | `:34, :49` | `device.py:385`, `eeg_demo.cc:404` |
| `pwr_off` | 3 | `:56, :71` | `device.py:361`, `eeg_demo.cc:561` |
| `pwr_on` | 7 | `:78, :93` | `device.py:262`, `eeg_demo.cc:510` |
| `init` | 24 | `:100, :118` | `device.py:347`, `eeg_demo.cc:422` |
| `stop` | 53 | `:125, :152` | `device.py:348, 360`, `eeg_demo.cc:390, 428` |
| `start` | 17 | `:159, :177` | `device.py:352`, `eeg_demo.cc:373` |
| `config_500` | 167 | `:184, :238` | `device.py:349-350` |
| `config_1000` | 167 | `:245, :299` | `device.py:349-350` |
| `config_2000` | 167 | `:306, :360` | `device.py:349-350` |
| `config_4000` | 167 | `:367, :421` | `device.py:349-350` |
| `config_8000` | 167 | `:428, :482` | `device.py:349-350` |
| `config_16000` | 167 | `:489, :543` | `device.py:349-350` |
| `config_imp_500` | 191 | `:550, :610` | `device.py:349-350` |
| `config_imp_1000` | 191 | `:617, :677` | `device.py:349-350` |
| `config_imp_2000` | 191 | `:684, :744` | `device.py:349-350` |
| `config_imp_4000` | 191 | `:751, :811` | `device.py:349-350` |
| `config_imp_8000` | 191 | `:818, :878` | `device.py:349-350` |
| `config_imp_16000` | 191 | `:885, :945` | `device.py:349-350` |

**All 19 sequences are precomputed static byte blobs. Nothing is patched dynamically.**
The config sequence is selected by *name* at runtime — `device.py:349-350`:

```python
seq_name = 'config_%s%d' % ('imp_' if self.measure_impedance else '', self._sampling_rate)
self._ctrl_out_in(getattr(ctrl_seq, seq_name))
```

Note the length difference: normal config = **167 bytes**, impedance config = **191
bytes** (+24 bytes). Impedance mode is entered *solely* by sending `config_imp_*` instead
of `config_*` — there is no separate impedance command, and no separate impedance flag on
the wire.

### 5.3 THE WIRE ENCODING — decoded

**The `ctrl_seq` byte stream is a bit-banged SPI transcript for TI ADS1299 ADCs, wrapped
in a nibble transport.** This was recovered by decoding, not documented anywhere.

`ctrl_seq.py` and `ctrl_seq.h` are **byte-for-byte identical in payload** — all 19
sequences × 3 arrays (57 arrays) were extracted from both and diffed; every byte matches.
`ctrl_seq.py:6-9` carries the regex recipe that generated it from the header. **The `.h`
is the source of truth.** Neither file contains a single function, macro, loop, or
expression — pure static data plus one struct definition.

#### 5.3.1 Two byte classes

| Class | Test | Meaning |
|---|---|---|
| **Control byte** | high nibble ≠ `0x5` | transport opcode |
| **Data byte** | high nibble = `0x5` | carries **2 bits** of SPI payload |

#### 5.3.2 The data-byte nibble code

The low nibble of a `0x5X` byte takes only four values in the entire corpus:

| Byte | low nibble | bits b3 b2 b1 b0 | symbol (X,Y) | payload |
|---|---|---|---|---|
| `0x50` | `0x0` | 0 0 0 0 | (0,0) | `00` |
| `0x55` | `0x5` | 0 1 0 1 | (0,1) | `01` |
| `0x5a` | `0xa` | 1 0 1 0 | (1,0) | `10` |
| `0x5f` | `0xf` | 1 1 1 1 | (1,1) | `11` |

The nibble is the 2-bit symbol `(X,Y)` **written twice**: `b3=X, b2=Y, b1=X, b0=Y`.

**Four data bytes = one 8-bit SPI octet, MSB pair first.**
Example: `0x50 0x5a 0x50 0x50` → `00 10 00 00` = `0x20`.

Independent proof of the bit positions: `stop_data_in_mask` uses `0xf5` at indices 27 and
40 (`ctrl_seq.h:139, 141`; `ctrl_seq.py:147, 149`). `0xf5` masks the low nibble to
`0b0101` = bits 2 and 0 — exactly **both copies of Y, with X entirely don't-care**. Only
the X/Y interleaving makes such a mask possible.

Encoder (inverse):

```c
static inline void put_octet(uint8_t *p, uint8_t v) {
    static const uint8_t sym[4] = { 0x50, 0x55, 0x5a, 0x5f };  /* 00,01,10,11 */
    p[0] = sym[(v >> 6) & 3];
    p[1] = sym[(v >> 4) & 3];
    p[2] = sym[(v >> 2) & 3];
    p[3] = sym[(v >> 0) & 3];
}
```

#### 5.3.3 Control opcode dictionary

| Opcode | Count | Reply | Meaning | Grade |
|---|---|---|---|---|
| `0x40` | 38 | `0x47` | Frame delimiter — every `data_out` starts and ends with it | proven structurally (all 19) |
| `0x00` | 5 | `0x00`, mask `0xfe` | Status slot; **reply bit 0 is don't-care** (device status flag) | inferred from masks |
| `0x30` | 3 | `0x38`, mask `0xff` | Probe; reply bit 3 must be set. Only in `check`/`pwr_on`. Reads as power-good / ADC-present interlock | inferred |
| `0x10` | 1 | `0x10` | Power down. Only non-delimiter byte in `pwr_off` | inferred from name |
| `0x63` | 1 | `0x63` | Only in `check`. **Meaning unknown** | unknown |
| `0x14` | 21 | `0x14` | Deselect / release SPI bus | inferred from position |
| `0x15` | 15 | `0x15` | **Select ADC target A** | proven by payload |
| `0x16` | 15 | `0x16` | **Select ADC target B** | proven by payload |
| `0x17` | 4 | `0x17` | **Select broadcast/command target** — only ever carries a single-octet ADS1299 system command, never register writes | proven by payload |
| `0x66` | 4 | `0x66` | Only ever immediately before a `0x17` block. Inter-command strobe/settle | inferred from position |
| `0x69` | 32 | `0x69` | **SPI block terminator** (deassert CS) | proven structurally |
| `0x80,0x90,0xa0,0xb0,0xc0,0xd0` | 1 each | echoed, mask `0xf0` | Timestamp nibble slots (§7.2) | proven |

`0x14`/`0x15`/`0x16`/`0x17` differ only in the low 2 bits — consistent with a 2-bit
chip-select field where `00` = none **(inferred)**.

The `data_in` census is identical to `data_out` except `0x40→0x47` (×38) and `0x30→0x38`
(×3). **The device echoes the command stream with exactly two substitutions.**

#### 5.3.4 Why the decode is certain

Applying §5.3.2 with no curve-fitting yields, on six independent sites:

- `init` → `0x11, 0x11, 0x06` = **SDATAC, SDATAC, RESET**
- `start` → `0x08`, then `0x10` = **START, RDATAC**
- `stop` → `0x11, 0x11`, then `0x20 0x00 0x00` ×2, then `0x0A` = **SDATAC×2, RREG(addr 0,
  n=1)+dummy ×2, STOP**
- `stop`'s expected reply at the RREG position decodes under its mask to `0b??_?1_1110` =
  **`0x3E`, the ADS1299 device ID**
- `config_500…config_16000` → `WREG CONFIG1` with `0x95…0x90`, decreasing exactly as the
  rate doubles, matching ADS1299 `DR[2:0]` **and matching the sequence names**

Six mutually consistent hits on a documented register map. The encoding is settled.
(ADS1299 register semantics are external datasheet knowledge; what is proven *from the
files* is the exact octet values.)

### 5.4 Sequence bytes, verbatim

#### `check` — len 6 (`ctrl_seq.h:10-29`, `ctrl_seq.py:12-32`)

```
out  : 40 00 30 40 63 40
in   : 47 00 38 47 63 47
mask : ff fe ff ff ff ff
```

No SPI payload — pure transport handshake. Liveness/link check.

#### `get_time` — len 7 (`ctrl_seq.h:31-50`, `ctrl_seq.py:34-54`)

```
out  : 40 80 90 a0 b0 c0 d0
in   : 47 80 90 a0 b0 c0 d0
mask : ff f0 f0 f0 f0 f0 f0
```

24-bit device timestamp in **microseconds**, six 4-bit nibbles, **little-endian nibble
order**. The `0xf0` masks make each reply's low nibble the payload. See §7.2.

#### `pwr_off` — len 3 (`ctrl_seq.h:52-71`, `ctrl_seq.py:56-76`)

```
out  : 40 10 40
in   : 47 10 47
mask : ff ff ff
```

#### `pwr_on` — len 7 (`ctrl_seq.h:73-92`, `ctrl_seq.py:78-98`)

```
out  : 40 00 30 14 00 30 40
in   : 47 00 38 14 00 38 47
mask : ff fe ff ff fe ff ff
```

Two `0x00`/`0x30→0x38` probes separated by `0x14`. No SPI payload. **`pwr_on` is flaky —
the retry loop in §6 is mandatory, not optional.**

#### `init` — len 24 (`ctrl_seq.h:94-116`, `ctrl_seq.py:100-123`)

```
out  : 40 00 15 50 55 50 55 69 16 50 55 50 55 69 14 66 17 50 50 55 5a 69 14 40
in   : 47 00 15 50 50 50 50 69 16 50 50 50 50 69 14 66 17 50 50 50 50 69 14 47
mask : ff fe ff f0 f0 f0 f0 ff ff f0 f0 f0 f0 ff ff ff ff ff ff ff ff ff ff ff
```

Decoded: `[40] [00] [15] <11> [69] [16] <11> [69] [14] [66] [17] <06> [69] [14] [40]`

| Step | Target | Octet | ADS1299 |
|---|---|---|---|
| 1 | `0x15` | `0x11` | **SDATAC** |
| 2 | `0x16` | `0x11` | **SDATAC** |
| 3 | `0x17` | `0x06` | **RESET** |

#### `stop` — len 53 (`ctrl_seq.h:118-149`, `ctrl_seq.py:125-157`)

```
out  : 40 14 00 66 15 50 55 50 55 69 16 50 55 50 55 69 14 15 50 5a 50 50 50 50
       50 50 50 50 50 50 16 50 5a 50 50 50 50 50 50 50 50 50 50 14 66 17 50 50
       5a 5a 69 14 40
in   : 47 14 00 66 15 50 50 50 50 69 16 50 50 50 50 69 14 15 50 50 50 50 50 50
       50 50 50 55 5f 5a 16 50 50 50 50 50 50 50 50 50 50 55 5f 5a 14 66 17 50
       50 50 50 69 14 47
mask : ff ff fe ff ff f0 f0 f0 f0 ff ff f0 f0 f0 f0 ff ff ff f0 f0 f0 f0 f0 f0
       f0 f0 f0 f5 ff ff ff f0 f0 f0 f0 f0 f0 f0 f0 f0 f5 ff ff ff ff ff ff ff
       ff ff ff ff ff
```

Decoded:

```
[40] [14] [00] [66] [15] <11> [69] [16] <11> [69] [14]
     [15] <20,00,00> [16] <20,00,00> [14] [66] [17] <0a> [69] [14] [40]
```

| Step | Target | Octets | Meaning |
|---|---|---|---|
| 1 | `0x15` | `11` | SDATAC |
| 2 | `0x16` | `11` | SDATAC |
| 3 | `0x15` | `20 00 00` | **RREG** addr `0x00` (ID), count `0x00` (=1 reg), + 1 dummy clock byte |
| 4 | `0x16` | `20 00 00` | same on target B |
| 5 | `0x17` | `0a` | **STOP** |

**The ID readback.** `stop_data_in[26..29]` = `50 55 5f 5a` with masks `f0 f5 ff ff`
(`ctrl_seq.h:131, 139`):

```
bits[7:6] = x x   (mask f0 -> both don't-care)
bits[5:4] = x 1   (mask f5 -> X don't-care, Y must be 1)
bits[3:2] = 1 1   (mask ff)
bits[1:0] = 1 0   (mask ff)
```

= `0b??_?1_1110` → **`0x3E`, the ADS1299 device ID**. Repeats at bytes 39-42 for target
`0x16`. **So `stop` doubles as the "is a real ADS1299 present" test** — the most useful
hardware-sanity constant in the whole corpus.

Note: the `0x15`/`0x16` RREG blocks in `stop` are **not** terminated by `0x69` — they run
straight into the next selector. The only place in the corpus where that happens. **Do
not "helpfully" add a terminator.**

#### `start` — len 17 (`ctrl_seq.h:151-173`, `ctrl_seq.py:159-182`)

```
out  : 40 17 50 50 5a 50 69 14 66 17 50 55 50 50 69 14 40
in   : 47 17 50 50 50 50 69 14 66 17 50 50 50 50 69 14 47
mask : ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff ff
```

Decoded: `[40] [17] <08> [69] [14] [66] [17] <10> [69] [14] [40]` → **START (0x08), then
RDATAC (0x10)** — the textbook ADS1299 acquisition-start pair.

### 5.5 The `config_*` family — 167 bytes each

Common decoded structure, identical for all six except one octet:

```
[40] [15] <41,00,DR, 45,07, 50,50,50,50,50,50,50,50, 4f,01,00,00, 55,00,20> [69]
     [16] <41,00,DR, 45,07, 50,50,50,50,50,50,50,50, 4f,01,00,00, 55,00,§§> [69]
     [14] [40]
```

| Octets | Command | Registers | Values |
|---|---|---|---|
| `41 00 DR` | `WREG` @ `0x01`, count 1 | `CONFIG1` | `DR` (below) |
| `45 07 50×8` | `WREG` @ `0x05`, count 8 | `CH1SET`…`CH8SET` | `0x50` each |
| `4f 01 00 00` | `WREG` @ `0x0F`, count 2 | `LOFF_SENSP`, `LOFF_SENSN` | `0x00`, `0x00` |
| `55 00 vv` | `WREG` @ `0x15`, count 1 | `MISC1` | `0x20` on A; `§§` on B (§5.8) |

`data_in` is the trivial echo; `data_in_mask` is **all `0xff` for all 167 bytes in all six
blobs**.

**Sample-rate encoding — the ONLY difference between the six blobs:**

| Sequence | CONFIG1 | bits | `DR[2:0]` | Rate | 4-byte encoding at idx 10-13 & 92-95 |
|---|---|---|---|---|---|
| `config_500` | `0x95` | `1001 0101` | `101` | 500 | `5a 55 55 55` |
| `config_1000` | `0x94` | `1001 0100` | `100` | 1000 | `5a 55 55 50` |
| `config_2000` | `0x93` | `1001 0011` | `011` | 2000 | `5a 55 50 5f` |
| `config_4000` | `0x92` | `1001 0010` | `010` | 4000 | `5a 55 50 5a` |
| `config_8000` | `0x91` | `1001 0001` | `001` | 8000 | `5a 55 50 55` |
| `config_16000` | `0x90` | `1001 0000` | `000` | 16000 | `5a 55 50 50` |

**Verified by byte-diff: the six 167-byte blobs are otherwise byte-identical.**

Fixed upper bits `1001 0---`: bit7=1 (reserved must-be-1), **bit6 `DAISY_EN`=0 →
daisy-chain mode**, bit5 `CLK_EN`=0 (oscillator output disabled), bit4=1 (reserved),
bit3=0. ADS1299 CONFIG1 reset default `0x96` = 250 SPS; the driver never selects 250.

`config_500_data_out` verbatim (`ctrl_seq.h:177-192`, `ctrl_seq.py:187-202`):

```
40 15 55 50 50 55 50 50 50 50 5a 55 55 55 55 50 55 55 50 50 55 5f 55 55
50 50 55 55 50 50 55 55 50 50 55 55 50 50 55 55 50 50 55 55 50 50 55 55
50 50 55 55 50 50 55 50 5f 5f 50 50 50 55 50 50 50 50 50 50 50 50 55 55
55 55 50 50 50 50 50 5a 50 50 69 16 55 50 50 55 50 50 50 50 5a 55 55 55
55 50 55 55 50 50 55 5f 55 55 50 50 55 55 50 50 55 55 50 50 55 55 50 50
55 55 50 50 55 55 50 50 55 55 50 50 55 55 50 50 55 50 5f 5f 50 50 50 55
50 50 50 50 50 50 50 50 55 55 55 55 50 50 50 50 50 52 50 50 69 14 40
```

`config_500_data_in` (`ctrl_seq.h:194-209`) is `47 15` + 80×`50` + `69 16` + 80×`50` +
`69 14 47`. `config_500_data_in_mask` (`ctrl_seq.h:211-226`) is 167×`0xff`. Same shape for
all six.

### 5.6 The `config_imp_*` family — 191 bytes each

```
[40] [15] <41,00,DR, 44,00,03, 45,07, 50×8, 4f,01,ff,00, 55,00,20> [69]
     [16] <41,00,DR, 44,00,03, 45,07, 50×8, 4f,01,ff,‡‡, 55,00,§§> [69]
     [14] [40]
```

23 octets per target — three more than non-impedance. **Exactly two differences** from
`config_<rate>`:

1. **Added:** `44 00 03` = `WREG` @ `0x04`, count 1 → **`LOFF = 0x03`**
2. **Changed:** `4f 01 00 00` → `4f 01 ff ‡‡` → **`LOFF_SENSP = 0xFF`** (was `0x00`);
   `LOFF_SENSN` = `0x00` on target A, ambiguous on target B (§5.8)

Everything else — CONFIG1/`DR`, all eight `CHnSET = 0x50`, `MISC1` — is **bit-identical**
to the matching non-impedance blob. Growth: 191 − 167 = 24 = 2 targets × 3 octets × 4
bytes. `data_in_mask` is all `0xff` across all 191 bytes.

CONFIG1 encodings sit at indices **10-13** and **104-107** (same values as §5.5).

`config_imp_500_data_out` verbatim (`ctrl_seq.h:537-554`, `ctrl_seq.py:553-570`):

```
40 15 55 50 50 55 50 50 50 50 5a 55 55 55 55 50 55 50 50 50 50 50 50 50
50 5f 55 50 55 55 50 50 55 5f 55 55 50 50 55 55 50 50 55 55 50 50 55 55
50 50 55 55 50 50 55 55 50 50 55 55 50 50 55 55 50 50 55 50 5f 5f 50 50
50 55 5f 5f 5f 5f 50 50 50 50 55 55 55 55 50 50 50 50 50 5a 50 50 69 16
55 50 50 55 50 50 50 50 5a 55 55 55 55 50 55 50 50 50 50 50 50 50 50 5f
55 50 55 55 50 50 55 5f 55 55 50 50 55 55 50 50 55 55 50 50 55 55 50 50
55 55 50 50 55 55 50 50 55 55 50 50 55 55 50 50 55 50 5f 5f 50 50 50 55
5f 5f 5f 5f 5c 5c 5c 5c 55 55 55 55 50 50 50 50 50 52 50 50 69 14 40
```

The other ten config blobs are losslessly reconstructible from these two by substituting
the 4-byte CONFIG1 encoding from the §5.5 table. **Verified by byte-diffing all twelve.**

### 5.7 Patch offsets, if you generate rather than table-lookup

A `0x5X` block for target T begins right after the T selector byte. Octet *j* occupies
indices `base + 4j` … `base + 4j + 3`, MSB pair first.

**167-byte `config_*`:** `0x15` selector at index 1, `base_A = 2`; `0x69` at 82; `0x16` at
83, `base_B = 84`; `0x69` at 164; `0x14` at 165; `0x40` at 166.

| Octet | Field | Target A | Target B |
|---|---|---|---|
| 0 | `WREG` @0x01 opcode `0x41` | 2-5 | 84-87 |
| 1 | count `0x00` | 6-9 | 88-91 |
| 2 | **CONFIG1 (sample rate)** | **10-13** | **92-95** |
| 3 | `WREG` @0x05 opcode `0x45` | 14-17 | 96-99 |
| 4 | count `0x07` (8 regs) | 18-21 | 100-103 |
| 5-12 | **`CH1SET`…`CH8SET` (gain/mux)** | **22-53** | **104-135** |
| 13 | `WREG` @0x0F opcode `0x4f` | 54-57 | 136-139 |
| 14 | count `0x01` (2 regs) | 58-61 | 140-143 |
| 15 | **`LOFF_SENSP`** | **62-65** | **144-147** |
| 16 | **`LOFF_SENSN`** | **66-69** | **148-151** |
| 17 | `WREG` @0x15 opcode `0x55` | 70-73 | 152-155 |
| 18 | count `0x00` | 74-77 | 156-159 |
| 19 | **`MISC1` (SRB1)** | **78-81** | **160-163** ← `0x52` anomaly at 161 |

**191-byte `config_imp_*`:** `base_A = 2`, `0x69` at 94, `0x16` at 95, `base_B = 96`,
`0x69` at 188, `0x14` at 189, `0x40` at 190. Octet order: 0=`0x41`, 1=count,
2=**CONFIG1**, 3=`0x44`, 4=count, 5=**`LOFF`**, 6=`0x45`, 7=count, 8-15=`CH1SET`…`CH8SET`,
16=`0x4f`, 17=count, 18=**`LOFF_SENSP`**, 19=**`LOFF_SENSN`**, 20=`0x55`, 21=count,
22=**`MISC1`**.

| Octet | Field | Target A | Target B |
|---|---|---|---|
| 2 | **CONFIG1 (sample rate)** | 10-13 | 104-107 |
| 5 | **`LOFF`** | 22-25 | 116-119 |
| 8-15 | **`CH1SET`…`CH8SET`** | 34-65 | 128-159 |
| 18 | **`LOFF_SENSP`** | 74-77 | 168-171 |
| 19 | **`LOFF_SENSN`** | 78-81 | **172-175** ← four `0x5c` anomalies |
| 22 | **`MISC1`** | 90-93 | 182-185 ← `0x52` anomaly at 185 |

### 5.8 FIVE MALFORMED BYTES — open risk

An exhaustive scan of all 57 arrays in both files for `0x5X` bytes whose low nibble is
outside `{0x0, 0x5, 0xa, 0xf}` found anomalies at exactly **5 distinct index positions**,
all in `data_out`, all in the config families, all on **target `0x16` only**, all
**identical across every rate variant**. No `data_in` and no `data_in_mask` byte anywhere
is malformed.

| Family | Index | Value | Field it lands in | Present in |
|---|---|---|---|---|
| `config_*` (167 B) | **161** | `0x52` | `MISC1` bits [5:4], target `0x16` | all 6 |
| `config_imp_*` (191 B) | **172,173,174,175** | `0x5c` ×4 | the whole of `LOFF_SENSN`, target `0x16` | all 6 |
| `config_imp_*` (191 B) | **185** | `0x52` | `MISC1` bits [5:4], target `0x16` | all 6 |

Citations: `config_500_data_out` idx 161 — `ctrl_seq.h:191` / `ctrl_seq.py:201`.
`config_imp_500_data_out` idx 172-175 — `ctrl_seq.h:552` / `ctrl_seq.py:568`; idx 185 —
`ctrl_seq.h:553` / `ctrl_seq.py:569`. Other `0x52` lines: `ctrl_seq.h:251` (1000),
`:311` (2000), `:371` (4000), `:431` (8000), `:491` (16000).

**Why they are ambiguous.** Under §5.3.2 the nibble is the symbol written twice. These
violate that:

- `0x52` → `0b0010`: first copy `(b3,b2)=(0,0)`, second copy `(b1,b0)=(1,0)`. **X
  disagrees.**
- `0x5c` → `0b1100`: first copy `(1,1)`, second copy `(0,0)`. **Both bits disagree.**

| Field | "first copy" reading | "second copy" reading |
|---|---|---|
| `config_*` target B `MISC1` | `0x00` — **SRB1 open** | `0x20` — **SRB1 closed** |
| `config_imp_*` target B `LOFF_SENSN` | `0xFF` — lead-off on all negative inputs | `0x00` — off |
| `config_imp_*` target B `MISC1` | `0x00` — SRB1 open | `0x20` — SRB1 closed |

**Assessment (inferred).** The "second copy" reading makes target `0x16` bit-identical to
target `0x15` in every field — the physically tidy outcome (one shared SRB1 reference,
impedance current only on positive inputs). The "first copy" reading makes the two ADC
groups deliberately asymmetric. Both values sit exactly where a hand-edit would land
(`0x5a→0x52` clears bit 3; `0x5f→0x5c` clears bits 1-0; `0x50→0x5c` sets bits 3-2),
consistent with someone hand-editing hex and touching only one of the two replicas — a
latent bug in the original tables. The `put_octet` encoder above can never emit `0x52` or
`0x5c`, itself evidence these were not machine-generated.

**Recommendation: ship byte-exact first.** Do not silently "fix" them. Then determine
empirically which replica the hardware latches — send a `config_*`, then `RREG MISC1` on
target `0x16`, and read back the SRB1 bit. **Currently unknown.**

#### Cross-check discrepancy — recorded, not resolved

The decode was performed twice independently. The second pass read target B's
`LOFF_SENSN` as **`0x88`** (= `1000 1000`, i.e. 2 of 8 negative inputs enabled) and target
B's `MISC1` as **`0x20`** with no ambiguity noted.

`0x88` is **not reachable** from `5c 5c 5c 5c` under the §5.3.2 code: the four canonical
readings are `0xFF` (both-b3b2), `0x00` (both-b1b0), `0xAA` (b3,b1) and `0x55` (b2,b0).
`0x88` would require the byte sequence `5a 50 5a 50`. Treat `0x88` as a transcription
error of that pass. The `MISC1 = 0x20` reading matches the "second copy" column above.

The exhaustive nibble-validity scan (which enumerated exactly five malformed positions
across all 57 arrays) is the more rigorous result and is what this document follows.
**Verify on hardware before relying on either.**

### 5.9 Register map summary

ADS1299 opcodes observed (proven by decode):

| Octet | Command | Where |
|---|---|---|
| `0x06` | RESET | `init` |
| `0x08` | START | `start` |
| `0x0A` | STOP | `stop` |
| `0x10` | RDATAC | `start` |
| `0x11` | SDATAC | `init` ×2, `stop` ×2 |
| `0x20` | RREG addr `0x00` | `stop` ×2 |
| `0x41` | WREG addr `0x01` | all 12 config blobs, ×2 targets |
| `0x44` | WREG addr `0x04` | 6 `config_imp_*`, ×2 targets |
| `0x45` | WREG addr `0x05` | all 12 config blobs, ×2 targets |
| `0x4f` | WREG addr `0x0F` | all 12 config blobs, ×2 targets |
| `0x55` | WREG addr `0x15` | all 12 config blobs, ×2 targets |

**Never observed:** `WAKEUP (0x02)`, `STANDBY (0x04)`, `RDATA (0x12)`, and any write to
`CONFIG2 (0x02)`, `CONFIG3 (0x03)`, `BIAS_SENSP (0x0D)`, `BIAS_SENSN (0x0E)`,
`LOFF_FLIP (0x11)`, `GPIO (0x14)`, `MISC2 (0x16)`, `CONFIG4 (0x17)`.

Register values written:

| Addr | Register | `config_*` | `config_imp_*` |
|---|---|---|---|
| `0x01` | CONFIG1 | `0x95`/`0x94`/`0x93`/`0x92`/`0x91`/`0x90` | same |
| `0x04` | LOFF | *not written* | `0x03` |
| `0x05`-`0x0C` | CH1SET…CH8SET | `0x50` ×8 | `0x50` ×8 |
| `0x0F` | LOFF_SENSP | `0x00` | `0xFF` |
| `0x10` | LOFF_SENSN | `0x00` (A), `0x00` (B) | `0x00` (A), ambiguous (B) |
| `0x15` | MISC1 | `0x20` (A), ambiguous (B) | `0x20` (A), ambiguous (B) |

**No CRC or checksum anywhere.** Neither file contains a CRC table, polynomial,
accumulator, or checksum field. Integrity is enforced solely by the masked comparison.
Frames carry no length prefix, no sequence number, no trailing checksum — they are
delimited only by the leading and trailing `0x40`.

Magic numbers worth keeping:

- **`0x3E`** — expected ADS1299 device ID in `stop_data_in` (§5.4)
- **`0x47`** — device echo of the `0x40` delimiter
- **`0x38`** — device echo of the `0x30` probe
- **`0x63`** — appears once, `check_data_out[4]`, echoed unchanged. **Unknown.**
- **`0xfe` masks** — status bit 0 free at `check[1]`, `pwr_on[1]`, `pwr_on[4]`, `init[1]`,
  `stop[2]`. **What that bit reports is unknown.**

### 5.10 Gain, channel enable, bias, test signal — what is NOT configurable

**Gain is hard-coded.** Every one of the 8 `CHnSET` registers is `0x50` in **all 12**
config blobs on **both** targets. `0x50` = `0101 0000b`:

| Bits | Field | Value | Meaning |
|---|---|---|---|
| [7] | `PDn` | 0 | channel powered up |
| [6:4] | `GAINn` | `101` | **PGA gain = 12** |
| [3] | `SRB2` | 0 | SRB2 switch **open** |
| [2:0] | `MUXn` | `000` | **normal electrode input** |

There is no gain-selection mechanism in the protocol. To add one, patch the `CHnSET`
octets per §5.7.

**Scaling inconsistency to flag.** `channels_table.py:6` uses `PERUNAMP_GAIN = (0.43 /
(1 << 24)) * 1e6`. A bare ADS1299 at gain 12 with a 4.5 V reference gives a 0.75 V
full-scale span, not 0.43 V — so there is almost certainly **additional analog scaling in
front of the ADC**, or a different VREF. **Do not derive the microvolt scale from the gain
bits; use the empirical constant.**

**Channel enable/disable is not supported.** All 8 `CHnSET` have `PDn = 0` → every channel
is always on. There is no channel-mask byte anywhere in either file.

Only **8** `CHnSET` registers are written per target × **2** targets = 16 register writes,
yet the product is a 32-channel amplifier. **(inferred)** `CONFIG1` has `DAISY_EN = 0`
(daisy-chain mode), in which chips share DIN so one `WREG` burst reaches every chip in the
chain. Two SPI targets, each driving a 2-chip chain, gives 4 × ADS1299 = 32 channels with
only 8 `CHnSET` writes per target. Fits the byte layout and the channel count, but
**nothing in these files states it — confirm on hardware.** Consequence: individual chips
within a chain cannot be addressed for per-channel config.

**Reference: SRB1 only; no bias/DRL drive at all.** `MISC1 = 0x20` on target `0x15` in all
12 blobs — bit 5 is `SRB1`, set = SRB1 pin connected to the negative input of all channels
(all channels measured single-ended against a common reference electrode). `SRB2` is `0`
in every `CHnSET`. **`CONFIG3` (0x03) is never written** — its reset value `0x60` leaves
the internal reference buffer *and* the bias amplifier powered down. **`BIAS_SENSP`
(0x0D) and `BIAS_SENSN` (0x0E) are never written** — no channel contributes to bias
derivation. So either on-board firmware configures `CONFIG3` out of band, or the board
supplies an external reference and does DRL in discrete analog. **Unknown which.** A
reimplementation that replays these sequences exactly behaves identically regardless.

**Test-signal injection is absent.** `CONFIG2` (holding `INT_CAL`/`CAL_AMP`/`CAL_FREQ`) is
never written; all `CHnSET` have `MUXn = 000`. The test-signal mux (`101`) and
shorted-input (`001`) settings never appear. **Proven by exhaustive absence** — the only
`WREG` addresses ever used are `0x01`, `0x04`, `0x05`, `0x0F`, `0x15`.

### 5.11 Config blobs are re-sendable

`eeg_demo.cc:436-499` re-sends a config blob **without** an intervening `init`, relying on
the preceding `stop` to have issued SDATAC. **Config blobs are safe to send repeatedly
between `stop` and `start`.**

---

## 6. ADC power-on

`device.py:260-272`, `eeg_demo.cc:506-528`. Up to 3 attempts:

```
for i in 0..2:
    ctrl_out_in(pwr_on)
    sleep 50 ms
    try ctrl_out_in(check) -> success, break
    except: set_alt(ALT_OFF); set_alt(ALT_CTRL)     # bus-level recovery
else: raise "Could not power on!"
sleep 150 ms
```

The alt-setting bounce (`ALT_OFF` then `ALT_CTRL`) is the documented recovery path when a
command fails — `device.py:268-269`, `eeg_demo.cc:521-524`.

---

## 7. Streaming start/stop

`device.py:344-362` — exact order performed by the sampling thread:

```
_last_timestamp = 0
_adc_power_on()                                        device.py:346  (see §6)
ctrl_out_in(init)                                      device.py:347
ctrl_out_in(stop)                                      device.py:348
ctrl_out_in(config_[imp_]<rate>)                       device.py:349-350
get_time()                                             device.py:351  (see §7.2)
ctrl_out_in(start)                                     device.py:352
set_alt(ALT_ISO_1 if rate == 16000 else ALT_ISO_2)     device.py:353
submit 8 iso transfers                                 device.py:354
loop: context.handleEvents()  while running or transfers outstanding
                                                       device.py:356-358
set_alt(ALT_CTRL)                                      device.py:359
ctrl_out_in(stop)                                      device.py:360
ctrl_out_in(pwr_off)                                   device.py:361
```

`eeg_demo.cc:419-499` does the same: `init`, `stop`, `get_time`, `config_*`, then per
capture `start` → set alt → iso → `check` → set alt `ALT_CTRL` → `stop`
(`eeg_demo.cc:365-395`).

**Alt selection rule**: alt 3 (`bInterval 1`) only for 16000 Hz; alt 4 (`bInterval 2`) for
every other rate — `device.py:353`, `eeg_demo.cc:378`.

### 7.1 Isochronous completion handling

`device.py:311-342`: on `TRANSFER_COMPLETED`, walk `getISOSetupList()` /
`getISOBufferList()` pairs, concatenating only descriptors whose own status is
`TRANSFER_COMPLETED` **and** `actual_length > 0`; the concatenated buffer plus a receive
timestamp is pushed to a queue. The transfer is resubmitted if still running, else closed
and removed. Partial and empty iso packets are normal — skip them, do not error.

C++ equivalent — `eeg_demo.cc:333-346`.

### 7.2 `get_time` — host↔device clock alignment

Run once before `start`. `device.py:378-391`:

```python
prev_time = local_clock()
while True:                       # spin until the clock ticks, for a fresh edge
    start_time = local_clock()
    if start_time != prev_time: break
d1 = time.perf_counter()
resp = self._ctrl_out_in(ctrl_seq.get_time)
d2 = time.perf_counter()
duration = d2 - d1
timestamp = 0
for i in range(6):
    timestamp |= (resp[1 + i] & 0xf) << (i * 4)   # 6 nibbles, LSB-first, resp[1..6]
self._time_diff = start_time - timestamp / 1000000 + duration / 2
```

The device clock is a **24-bit microsecond counter carried as 6 nibbles in the low 4 bits
of response bytes 1..6, least-significant nibble first**. Identical extraction in
`eeg_demo.cc:409-411`. `duration / 2` is a round-trip-latency midpoint correction.

---

## 8. Sample packet format — the wire layout

### 8.1 Geometry

`device.py:80-86`, `eeg_demo.cc:198-203`:

```
ADS_CH_NUM      = 8      channels per ADC chip
ADS_NUMBER      = 4      ADC chips
TOTAL_CHANNELS  = 1 + 8 = 9         (1 status word + 8 channels, per chip)
ADS_CH_DATA_LEN = 9 * 3 = 27        bytes per chip
PKT_LEN         = 4 + 4 * 27 = 112  bytes per sample packet
```

One sample = **112 bytes**, carrying 32 EEG channels + 4 status words + timestamp +
event byte.

### 8.2 Byte layout of one 112-byte packet

```
offset 0..2   : 24-bit timestamp, LITTLE-endian, microseconds
offset 3      : event byte
offset 4..30  : ADC chip 0: status(3B) + ch0..ch7 (3B each), BIG-endian
offset 31..57 : ADC chip 1: same
offset 58..84 : ADC chip 2: same
offset 85..111: ADC chip 3: same
```

Timestamp — `device.py:100`:

```python
timestamp = struct.unpack('<I', chunk[:4])[0] & 0x00FFFFFF
```

Low 3 bytes of a little-endian u32, masked to 24 bits (byte 3 is the event byte, masked
away). Confirmed by `eeg_demo.cc:217-220`:

```c
unsigned timestamp = 0;
for (unsigned i=0; i<3; ++i) timestamp += data[i] << (i*8);
unsigned event = data[3];
```

**Units: microseconds**, wrapping at `1<<24` — proven by `device.py:366-368`, which adds
`(1 << 24) / 1000000` seconds on wraparound and divides raw values by 1e6.

Channel samples are **24-bit big-endian two's complement** — `device.py:102-107` places
the 3 bytes into positions 1..3 of a 4-byte big-endian int32, then sign-extends:

```python
result[:, :, 1:] = chunk
result = result.view(dtype='>i4').reshape(ADS_NUMBER, TOTAL_CHANNELS)
ch_data[ch_data >= (1 << 23)] -= (1 << 24)
```

Same in C++ — `eeg_demo.cc:178-196` (`b2u24` MSB-first, `u2s_24bit` sign conversion).

### 8.3 Event byte

`device.py:101`:

```python
event = chunk[3] ^ 0x0F
```

The event byte is **XOR-inverted with `0x0F`** — the low 4 bits are active-low on the
wire. `eeg_demo.cc:220` does *not* invert (it only dumps raw), so the inversion is a
driver-level convention introduced by the Python layer.

Bit meanings — `device.py:136-139`:

```
EVENT_DOUT1 = 1 << 0
EVENT_DOUT2 = 1 << 1
EVENT_RIN1  = 1 << 2      helper: SampleData.is_rin1_set, device.py:118-120
EVENT_RIN2  = 1 << 3      helper: SampleData.is_rin2_set, device.py:122-124
```

RIN = digital trigger inputs; DOUT = digital outputs.

The event byte is appended as a **33rd channel** — `device.py:114-116`:

```python
@property
def ch_data_with_events(self):
    return np.concatenate((self.ch_data, [self.events]))
```

Hence `PHYSICAL_CHANELL_COUNT = 33` (sic — typo in the original) — `amplifier.py:170`.

### 8.4 Status words

Four 24-bit status words, one per ADC chip, at offset `4 + n*27` — `device.py:105`,
`eeg_demo.cc:224-227`. Parsed into `SampleData.status` but **never used** by any consumer
in the tree. **(inferred)** ADS1299-style status word (`1100` + `LOFF_STATP` +
`LOFF_STATN` + `GPIO`) — no code in the tree confirms this.

### 8.5 Packet alignment contract

`450 / 112 = 4.017…` — an iso packet is **not** an integer number of samples.

`device.py:88-92`: if `len(data) % 112 != 0`, the whole buffer is logged as
`"WRONG SIZE"` and **discarded** — no samples yielded. `eeg_demo.cc:207-213` likewise
dumps it as a comment line.

The driver concatenates **all completed iso packets of one transfer** into a single buffer
before parsing (`device.py:322-332`), so alignment holds at the *transfer* level, not the
packet level **(inferred)**. Partial packets are never reassembled across transfers.

---

## 9. Timing and clock correction

### 9.1 Sampling rates

`device.py:132`:

```python
SAMPLING_RATES = [500, 1000, 2000, 4000, 8000, 16000, ]
```

Default `2000` (`device.py:171`); the setter raises if changed while running
(`device.py:192-196`). `amplifier.py:206` sets `500` for the high-level amplifier.
Advertised per model at `channels_table.py:12, 43, 82, 121, 152`.

**16000 Hz is the only rate using alt setting 3** — `device.py:353`.

`eeg_demo.cc:436-498` exercises 500, 2000, 4000, 8000, 16000 plus impedance variants at
500, 4000, 16000.

### 9.2 Per-sample timestamp reconstruction

`device.py:364-369`:

```python
def _get_timestamp(self, timestamp):
    if timestamp < self._last_timestamp:
        self._time_diff += (1 << 24) / 1000000     # 24-bit wrap = 16.777216 s
    self._last_timestamp = timestamp
    return self._time_diff + timestamp / 1000000
```

Device time wraps every **16.777216 s**; wrap is detected by a backwards step, and the
host-side offset (`_time_diff`, seeded by `get_time()`) is bumped. Output is an absolute
host-clock timestamp in seconds.

`local_clock` is `PyAmplifier.local_clock` (the LSL clock) when the native lib is
available, else `time.time` — `device.py:17-22`.

### 9.3 Long-run drift correction

`amplifier.py:243` constructs `PerunAmpTimestampCorrecter(sampling_rate=...)`;
`amplifier.py:261` applies it per packet. Algorithm — `ts_correcter.py`:

- First packet establishes `_first_sample_ts`, returned uncorrected — `:45-48`
- **No correction at all for the first 10 s** — `:52-54`
- **First regression only after 200 s** (`first_correction_after_s=200`) — `:17, 56-58`
- Re-fit **every 5 s** thereafter (`correction_every_s=5`) — `:16, 65-68`
- Fit buffer holds **200 s** of samples — `:23`
- `linregress(pc_ts_signal, pc_ts_packet_uncorr)`, halving the window until
  `rvalue >= 0.9999` or the window drops below ~1 s — `:135-146`
- `correction_coeff = 1/slope`, `offset = -(intercept/slope)` — `:150-151`
- **Monotonicity guard**: if the new fit would move a timestamp backwards, the offset is
  ramped in gradually at rate `0.5` rather than stepped — `:156-172`
- A one-time `_radio_time_offset` = mean device-minus-host offset over the first 10 s —
  `:130-133`
- Only the *first* sample of each packet has a distinct timestamp; the fit masks out
  repeats: `mask = np.hstack((False, np.abs(np.diff(pc_ts_signal)) > 0))` — `:123-128`

This class lives in the perun8 package but is used verbatim by the Perun32 amplifier.

---

## 10. Channel tables, gain, and reindexing

### 10.1 Gain — raw counts to microvolts

`channels_table.py:3, 6`:

```python
# 0.43 volts per per bits * 1e6 to get microvolts
PERUNAMP_GAIN = (0.43 / (1 << 24)) * 1e6
```

i.e. **`µV = raw * (0.43 / 2^24) * 1e6 + offset`**, ≈ `0.02563 µV` per LSB.

Per-channel offsets: **ExG `-30.0`** (`channels_table.py:15`), **AUX/GSR `-60.0`**
(`channels_table.py:25, 103`).

≈ **0.02562999725341797 µV/LSB**. Full scale for signed 24-bit: `±2^23 * gain =
±215000 µV = ±0.215 V` (span 0.43 V).

All ExG/AUX/GSR channels declare `bit_length=24`, `exp=-6`, `is_signed=True` —
`channels_table.py:18-20`. The Events channel declares `bit_length=5`, `exp=1`,
`is_signed=False`, `impedance=NOT_APPLICABLE` — `channels_table.py:32-37`, and gets the
default `gain=1.0`, `offset=0.0` (`eeg_amplifier.py:35-38`) since no gain/offset argument
is passed.

**Where 0.43 comes from: nowhere in code — it is a hard-coded literal.** **(inferred)** it
is `2 * VREF / PGA_gain`. The decoded `CHnSET = 0x50` gives PGA ×12 (§5.10), so
`2 * VREF / 12 = 0.43 V` ⟹ **VREF ≈ 2.58 V**. No reference or calibration read exists
anywhere in the driver, so it is a firmware/board constant. This does not match a bare
ADS1299 at 4.5 V VREF, confirming extra analog scaling or a different reference.

**CRITICAL: the driver does NOT scale the outgoing signal.** `_get_samples` puts **raw
integer counts** into the `SamplePacket` (`amplifier.py:252-270`). `self._gains` is used
**only** for `microvolt_samples` in the impedance path (`amplifier.py:264`), with `_gains`
and `_offsets` pulled from the current description at `amplifier.py:331-332`. Gain and
offset ship as *metadata* via `channel_gains` / `channel_offsets`
(`eeg_amplifier.py:111-117`); the conversion `counts * gain + offset` is applied
downstream, by the LSL streamer at `obci_to_lsl.py:67` (§12.5) or by Svarog.
**A rewrite must explicitly decide whether it emits counts or µV, and say so in the LSL
metadata.** The `-30.0` / `-60.0` offsets are never applied anywhere inside the driver.

### 10.2 Per-model channel composition

| model | display name | ExG | AUX | GSR | Events | Total | `channels_table.py` |
|---|---|---|---|---|---|---|---|
| `old` | `Perun32` | 24 | 8 | no | 1 | **33** | `:10-39` (ExG `range(24)` `:21`, AUX `range(8)` `:30`) |
| `a` | `Perun32 A` | 23 | 7 | yes | 1 | **32** | `:41-78` (`:52`, `:61`, GSR `:62-70`) |
| `b` | `Perun32 B` | 24 | 7 | yes | 1 | **33** | `:80-117` (`:91`, `:100`, GSR `:101-109`) |
| `c` | `Perun32 C` | 24 | 8 | no | 1 | **33** | `:119-148` |
| `d` | `Perun32 D` | 24 | 8 | no | 1 | **33** | `:150-178` |

The raw device vector is always **33 wide** (32 ADC + 1 Events) — `amplifier.py:170`.
Models differ in how those 32 are *labelled and reordered*, and model `a` drops one.

**`c` and `d` are channel-identical to `old`** — they differ only in the reported name
string and in whether the DB25 reindex is applied (§10.3). `a` is the only 32-channel
model. `a` and `b` are the only models with GSR, which replaces `AUX_8` **(inferred from
`channels_table.py:92-109` vs `:131-139`: GSR is physically the 8th AUX input)**.

#### Full ordered channel lists, verbatim

Names are generated by `"ExG_%d" % (i + 1)` / `"AUX_%d" % (i + 1)`
(`channels_table.py:13, 22, …`) — 1-based.

**`old`** (`name="Perun32"`, `channels_table.py:10-39`) — 33:

```
ExG_1, ExG_2, ExG_3, ExG_4, ExG_5, ExG_6, ExG_7, ExG_8, ExG_9, ExG_10, ExG_11, ExG_12,
ExG_13, ExG_14, ExG_15, ExG_16, ExG_17, ExG_18, ExG_19, ExG_20, ExG_21, ExG_22, ExG_23, ExG_24,
AUX_1, AUX_2, AUX_3, AUX_4, AUX_5, AUX_6, AUX_7, AUX_8,
Events
```

**`a`** (`name="Perun32 A"`, `channels_table.py:41-78`) — 32:

```
ExG_1, ExG_2, ExG_3, ExG_4, ExG_5, ExG_6, ExG_7, ExG_8, ExG_9, ExG_10, ExG_11, ExG_12,
ExG_13, ExG_14, ExG_15, ExG_16, ExG_17, ExG_18, ExG_19, ExG_20, ExG_21, ExG_22, ExG_23,
AUX_1, AUX_2, AUX_3, AUX_4, AUX_5, AUX_6, AUX_7,
GSR,
Events
```

**`b`** (`name="Perun32 B"`, `channels_table.py:80-117`) — 33:

```
ExG_1, ExG_2, ExG_3, ExG_4, ExG_5, ExG_6, ExG_7, ExG_8, ExG_9, ExG_10, ExG_11, ExG_12,
ExG_13, ExG_14, ExG_15, ExG_16, ExG_17, ExG_18, ExG_19, ExG_20, ExG_21, ExG_22, ExG_23, ExG_24,
AUX_1, AUX_2, AUX_3, AUX_4, AUX_5, AUX_6, AUX_7,
GSR,
Events
```

**`c`** (`name="Perun32 C"`, `channels_table.py:119-148`) and **`d`**
(`name="Perun32 D"`, `channels_table.py:150-178`) — 33 each, identical lists:

```
ExG_1, ExG_2, ExG_3, ExG_4, ExG_5, ExG_6, ExG_7, ExG_8, ExG_9, ExG_10, ExG_11, ExG_12,
ExG_13, ExG_14, ExG_15, ExG_16, ExG_17, ExG_18, ExG_19, ExG_20, ExG_21, ExG_22, ExG_23, ExG_24,
AUX_1, AUX_2, AUX_3, AUX_4, AUX_5, AUX_6, AUX_7, AUX_8,
Events
```

#### What does NOT exist

**No accelerometer, no battery channel, no saw/counter/test-ramp.** A grep for
`saw|battery|accel|trigger|gsr` across the whole perun32 package matches only the two
`GSR` lines (`channels_table.py:62, 101`). The only non-analog channel is `Events`.

### 10.3 DB25 reindexing

`amplifier.py:208-213` selects the map by model:

```python
if self._device.model in ['b', 'c', 'd']:
    self._reindex_array = self._db25_friendly_reindex
elif self._device.model == 'a':
    self._reindex_array = self._db25_friendly_reindex[0:23] + self._db25_friendly_reindex[24:]
elif self._device.model == 'old':
    self._reindex_array = list(range(33))          # identity — no reindexing
```

The map — `amplifier.py:309-313`:

```python
aux    = [24, 25, 26, 27, 28, 29, 30, 31]
events = [32, ]
db25_adc_channels_order = [0, 1, 18, 2, 9, 3, 19, 13, 20, 4, 8, 5, 21, 15, 22, 6, 10, 7, 23, 16,
                           17, 11, 12, 14]
self._db25_friendly_reindex_value = db25_adc_channels_order + aux + events
```

Applied as a numpy column gather — `amplifier.py:316-320`:

```python
samples = samples[:, self._reindex_array]
```

The full mapping table (Svarog order ↔ 10-20 cap label ↔ driver label ↔ ADC channel ↔
DB25 pin) is in the docstring at `amplifier.py:279-304`. First rows:

```
Svarog  Cap    Driver    ADC ch   DB25 pin
0       Fp1    Exg_1     0        1
1       Fp2    Exg_2     1        14
2       F7     Exg_3     18       6
3       F3     Exg_4     2        2
4       Fz     Exg_5     9        10
...
23      AFz/GND Exg_24   14       25
        REF              REF      9
```

Model `a` drops entry #23 of `db25_adc_channels_order` — the value `14`, i.e. the
`AFz/GND` / `Exg_24` row (it has 23 ExG channels, not 24).

#### Resolved mapping — `_reindex_array[k]` = raw ADC index that becomes output channel k

**`old`** (identity): `ExG_1..ExG_24 → ADC 0..23`, `AUX_1..AUX_8 → ADC 24..31`,
`Events → 32`.

**`b`, `c`, `d`** (full 33-entry table):

| out | name (`c`/`d`) | name (`b`) | ADC |
|---|---|---|---|
| 0 | ExG_1 | ExG_1 | 0 |
| 1 | ExG_2 | ExG_2 | 1 |
| 2 | ExG_3 | ExG_3 | 18 |
| 3 | ExG_4 | ExG_4 | 2 |
| 4 | ExG_5 | ExG_5 | 9 |
| 5 | ExG_6 | ExG_6 | 3 |
| 6 | ExG_7 | ExG_7 | 19 |
| 7 | ExG_8 | ExG_8 | 13 |
| 8 | ExG_9 | ExG_9 | 20 |
| 9 | ExG_10 | ExG_10 | 4 |
| 10 | ExG_11 | ExG_11 | 8 |
| 11 | ExG_12 | ExG_12 | 5 |
| 12 | ExG_13 | ExG_13 | 21 |
| 13 | ExG_14 | ExG_14 | 15 |
| 14 | ExG_15 | ExG_15 | 22 |
| 15 | ExG_16 | ExG_16 | 6 |
| 16 | ExG_17 | ExG_17 | 10 |
| 17 | ExG_18 | ExG_18 | 7 |
| 18 | ExG_19 | ExG_19 | 23 |
| 19 | ExG_20 | ExG_20 | 16 |
| 20 | ExG_21 | ExG_21 | 17 |
| 21 | ExG_22 | ExG_22 | 11 |
| 22 | ExG_23 | ExG_23 | 12 |
| 23 | ExG_24 | ExG_24 | 14 |
| 24-30 | AUX_1..AUX_7 | AUX_1..AUX_7 | 24..30 |
| 31 | AUX_8 | **GSR** | 31 |
| 32 | Events | Events | 32 |

**`a`** (entry #23, value `14`, removed):

| out | name | ADC |
|---|---|---|
| 0..22 | ExG_1..ExG_23 | 0, 1, 18, 2, 9, 3, 19, 13, 20, 4, 8, 5, 21, 15, 22, 6, 10, 7, 23, 16, 17, 11, 12 |
| 23..29 | AUX_1..AUX_7 | 24..30 |
| 30 | GSR | 31 |
| 31 | Events | 32 |

Model `a` therefore **never reports raw ADC channel 14**.

Within the raw vector, channel order is block-major: ADC chip `n`, channel `i` → raw index
`n*8 + i` — `device.py:106`.

---

## 11. Impedance measurement

### 11.1 How impedance mode is entered

Set `device.measure_impedance = True` (`device.py:174`, set from
`amplifier.py:242`) **before** `start()`. The only wire-level effect is that
`device.py:349-350` sends `config_imp_<rate>` instead of `config_<rate>`. Nothing else in
the streaming path changes: same endpoints, same packet format, same 112-byte layout,
same `start`/`stop` sequences.

**Register-level truth** (decoded, §5.6). `config_imp_*` differs from `config_*` in
exactly two ways:

1. **`LOFF = 0x03`** written to ADS1299 register `0x04`. Decoding:
   `COMP_TH[7:5]=000` (comparator threshold 95%/5%), `ILEAD_OFF[3:2]=00` →
   **lead-off current = 6 nA**, `FLEAD_OFF[1:0]=11` → **AC lead-off excitation at
   f_DR / 4**.
2. **`LOFF_SENSP = 0xFF`** (was `0x00`) — lead-off current enabled on **all eight positive
   inputs** IN1P…IN8P of both ADC targets.

Everything else is bit-identical: same `CONFIG1`/rate, same `CHnSET = 0x50` (so **same
gain and same normal-electrode MUX — channels are NOT switched to any test mux**), same
`MISC1`.

Two independent confirmations that the `LOFF = 0x03` decode is right:

- `ILEAD_OFF = 00` decodes to 6 nA, and `amplifier.py:86` independently hard-codes
  `IMPEDANCE_MEASURING_CURRENT_NAMPS = 6  # nanoAmperes`
- `FLEAD_OFF = 11` decodes to excitation at f_DR/4, and the host-side peak filter is
  centred at `sampling_rate / 4` (`amplifier.py:73`)

**Consequence for the rewrite: impedance and EEG are acquired simultaneously on the same
stream.** No separate data path, endpoint, or sequence. Load `config_imp_<rate>`, run the
normal `start`, and demodulate the f_DR/4 tone out of the ordinary sample stream.

### 11.2 Deriving impedance from samples

`amplifier.py:79-158` (`ImpedanceCalculator`). Input is **samples already scaled to
microvolts** (`amplifier.py:264`). Pipeline:

1. **Band-pass at `fs/4`.** An IIR peak filter centred at `sampling_rate / 4` with
   bandwidth 5 Hz — `amplifier.py:70-76`:
   ```python
   bandwidth = 5  # Hz
   w0 = (self._sampling_rate / 4) / (self.sampling_rate / 2)   # normalised = 0.5
   Q  = self._sampling_rate / 4 / bandwidth
   b, a = iirpeak(w0, Q=Q)
   ```
   **The impedance excitation frequency is therefore `fs/4`** — 125 Hz at 500 Hz, 1000 Hz
   at 4000 Hz, etc. Note the constructor default is `sampling_rate=128`
   (`amplifier.py:18`) and `ImpedancePeakFilter()` is instantiated **with no argument** at
   `amplifier.py:90` — so the peak filter actually runs at the 128 Hz default, i.e.
   centred at 32 Hz normalised 0.5, regardless of the real sampling rate. Since `w0` works
   out to `0.5` for *any* sampling rate, the centre is always Nyquist/2; only `Q` differs
   (32/5 = 6.4 instead of `fs/20`). **(inferred)** likely an original bug, but it is what
   the calibration constants below were fitted against — replicate as-is.

2. **Square, then running mean.** `squared = filtered ** 2`, pushed into a deque, then
   convolved with a boxcar kernel — `amplifier.py:126-134`.
   - RMS window `_rms_size = 16` for `sampling_rate <= 1500`
   - RMS window `_rms_size = 512` for `sampling_rate > 1500` — `amplifier.py:98, 101-103`
   - Deque length `max(rms_size * 2, samples_per_packet * 2)` — `amplifier.py:107`
   - The trailing `rms_size/2 + 1` samples are dropped to avoid convolution edge
     artefacts — `amplifier.py:136-140`

3. **RMS → amplitude → impedance** — `amplifier.py:142-146`:
   ```python
   rms        = running_average_relevant ** 0.5
   amplitude  = 2 ** 0.5 * rms
   impedances = amplitude / self.IMPEDANCE_MEASURING_CURRENT_NAMPS
   impedances = (impedances - self.PERUNAMP32_CALIBRATION_OFFSET) / self.PERUNAMP32_CALIBRATION_GAIN
   ```

**Constants** — `amplifier.py:84-86`:

```python
PERUNAMP32_CALIBRATION_OFFSET   = 0.39693829
PERUNAMP32_CALIBRATION_GAIN     = 0.72519778
IMPEDANCE_MEASURING_CURRENT_NAMPS = 6      # nanoAmperes
```

**Closed form:**

```
Z[kΩ] = ( sqrt(2) * sqrt( movavg_N( peakfilter_fs/4( x[µV] )^2 ) ) / 6
          - 0.39693829 ) / 0.72519778
```

with `N = 16` for `fs <= 1500`, `N = 512` for `fs > 1500`.

**Units.** `µV / nA = 1e-6 V / 1e-9 A = 1e3 Ω`, so the result is in **kilo-ohms**.
Confirmed by the disconnection heuristic comparing against `10` with the comment
"10 kOhms" (`amplifier.py:148-153`). The calibration is affine in kΩ: subtract 0.397 kΩ,
divide by 0.725.

**Latency.** The convolution runs over a **channel-major flattened** array, so each
channel's block is contiguous and only block edges are contaminated — hence the
`end = -(rms_size/2 + 1)` trim. Consequence: **the reported impedance lags the signal by
about `rms_size/2 + 1` samples** — 9 samples at low rates, **257 samples at
`fs > 1500`**.

**Per-rate settings table:**

| fs (Hz) | Excitation `fs/4` | Peak-filter Q *actually used* | Notch Q (published + applied) | RMS N | `> 2000` DC heuristic |
|---|---|---|---|---|---|
| 500 | 125 | 6.4 | 25 | 16 | no |
| 1000 | 250 | 6.4 | 50 | 16 | no |
| 2000 | 500 | 6.4 | 100 | 512 | no |
| 4000 | 1000 | 6.4 | 200 | 512 | yes |
| 8000 | 2000 | 6.4 | 400 | 512 | yes |
| 16000 | 4000 | 6.4 | 800 | 512 | yes |

The "Q actually used" column is `128/4/5 = 6.4` for every rate, because of the
missing-argument bug at `amplifier.py:90` (§11.2 step 1). The "notch Q" column is the
*intended* value, `fs/4/5`. **The calibration constants were fitted with the bug present**
— fixing it invalidates them.

Note `w0` simplifies to **0.5 for every sampling rate** (scipy normalises to Nyquist =
1.0), so the filter centre is always `fs/4` in Hz regardless of the value passed. Only `Q`
is affected by the bug.

**Latent crash.** For `sampling_rate <= 1500`, `self._buffer` is never created in
`__init__` — `_create_buffer()` is called only inside the `> 1500` branch
(`amplifier.py:101-104`) or on a packet-shape change (`:116-121`). If the first packet has
exactly 8 samples with an unchanged channel count, `len(self._buffer)` at
`amplifier.py:130` raises `AttributeError`. Initialise the buffer unconditionally.

**Calibration provenance** — `amplifier.py:80-83` (verbatim comment):

```
# correction from calibration (measuring known set of resistors):
# 2 amps, different channels: EXG0, EXG1, EXG2, AUX0, AUX1, AUX7 at 500 and 4000 Hz sampling rate
# results in quite good (10%) measurement, to getter better results we would need calibration for
# every channel on every amp
```

So: **±10 % accuracy, calibrated on 2 amplifiers at 500 and 4000 Hz only.**

### 11.3 Infinite-impedance (disconnected electrode) detection

Two mechanisms, `amplifier.py:123-125` and `:148-154`:

```python
# 1. ADC rail saturation
mask_positive_overdrive = samples > ((2 ** 24) / 2 - 2) * PERUNAMP_GAIN
mask_negative_overdrive = samples < - ((2 ** 24) / 2 + 2) * PERUNAMP_GAIN
infinity_mask = np.logical_or(mask_negative_overdrive, mask_positive_overdrive)

# 2. High-rate heuristic: big DC offset AND implausibly low impedance
if self._sampling_rate > 2000:
    high_dc_offset = np.logical_or((samples >  4000000 * PERUNAMP_GAIN),
                                   (samples < -4000000 * PERUNAMP_GAIN))
    low_impedance  = impedances < 10                     # kOhms
    infinity_mask  = np.logical_or(infinity_mask, np.logical_and(high_dc_offset, low_impedance))
```

Computed thresholds:

| Threshold | Expression | Value |
|---|---|---|
| positive overdrive | `((2^24)/2 - 2) * PERUNAMP_GAIN` | **+214 999.9487 µV** |
| negative overdrive | `-((2^24)/2 + 2) * PERUNAMP_GAIN` | **−215 000.0000 µV** |
| high DC offset | `4000000 * PERUNAMP_GAIN` | **±102 519.99 µV ≈ ±102.52 mV** |

`amplifier.py:150` comment: "4000000 and 10 kOhms is from observing empirical data - from
working amp". The `> 2000` test is strict, so the heuristic applies at 4000/8000/16000 but
**not** at 2000.

Channel selection: `self._indexes = [i for i in range(n) if flags[i] == Impedance.PRESENT]`
(`amplifier.py:93-95`) — only `PRESENT` channels are measured. `Events` and `GSR` are
`NOT_APPLICABLE` and excluded (`amplifier.py:228-229` skips them when marking `PRESENT`).

Until the RMS deque is full, **all impedances are reported as `inf`** —
`amplifier.py:155-156`. Masked channels are set to `inf` at `:157`.

### 11.4 Separate notch filter for the signal path

`ImpedanceNotchFilter` (`amplifier.py:17-67`) is the *notch* counterpart (`iirnotch`,
same `w0 = fs/4` and `Q`) used to remove the impedance excitation tone from the EEG when
`impedance_filter` is on — `amplifier.py:268-269`. It is instantiated with the real
sampling rate at `amplifier.py:325-327`. Its `b, a` coefficients are published into the
channel description so downstream consumers know what was applied —
`amplifier.py:231-233`.

Note the two flags are independent:
- `measure_impedance` → device sends `config_imp_*`, impedances are computed
- `impedance_filter` → the notch is applied to the outgoing EEG samples

Both default to **on** in the peer config (`perun32_peer.ini:19-20`).

### 11.5 `perun_impedance_signal_bandwith_matching.py` — offline tool, NOT runtime

**This script is not on the runtime path.** It is a manual analysis tool. Docstring
verbatim, `imp_bandwidth.py:7-11`:

```
USES CSV FFT SAVED FROM SVAROG TO ALIGN/CHECK FILTERS FOR IMPEDANCE
THIS IS A SCRIPT TO RUN MANUALLY TO CHECK IMPEDANCE FILTERS MATCH TO ACTUAL SIGNAL OF THE
IMPEDANCE CURRENT
TO DECIDE ON IMPEDANCE FILTER BANDWITH
```

- `__main__` (`:109-117`): folder from `sys.argv[1]`, loads `<folder>/{f}.csv`
  (`delimiter=';'`) for `freqs = [500, 1000, 2000, 4000, 8000, 16000]` (`:111`) — one FFT
  dump per **sampling rate**, not per frequency.
- `fit_iirpeak(f, fft_data)` (`:13-32`): col0 = frequency, col1 = power. Fit band
  `f/4 ± 10 Hz` (`bw = 20`, `:16-18`). Fits `|H(w)|^2 * scale + offset` of
  `iirpeak((f/4)/(f/2), Q)` with free params `Q, scale, offset`, `p0=[8000, 1, 0]`,
  `method='lm'`, `ftol=gtol=1e-12` (`:29`).
- `visualise` (`:34-91`): plots the measured spectrum over `f/4 ± 30 Hz` and overlays the
  chosen design: `bw = 5; Q = f / 4 / bw` (`:60-61`).

**The conclusion of the whole exercise is a 5 Hz-bandwidth peak filter at `fs/4`** —
exactly what the runtime hard-codes at `amplifier.py:35-37, 72-74`.

Rejected alternatives, left commented out: fixed `Q = 800` per rate, and
`Q = f/4/125*200` / `f/4/125*100` (`:71-81`); a 0.6 Hz notch `Q = f / 4 / 0.6` in
`visualise2` (`:94-106`, only reachable from a commented-out line at `:116`, and it
references undefined globals `scale`/`offset` at `:103` so it would crash).

**(inferred)** `imp_bandwidth.py:25` rescales `w` with `f * 2 / np.pi` while every other
site uses `(f/2)/np.pi` — a leftover; harmless because `w` is unused in the fit.

The runtime effect of all this is entirely baked into the precomputed `config_imp_*` byte
blobs plus the two filter classes. **Nothing in this file needs porting.**

---

## 12. LSL output contract

### 12.1 StreamInfo

`obci_to_lsl.py:40-44`:

```python
self._stream_info = StreamInfo(self._stream_name,
                               type='EEG',
                               channel_count=channel_count_to_stream,
                               nominal_srate=self._sampling_rate,
                               )
```

| Parameter | Value | Citation |
|---|---|---|
| `name` | `self._stream_name` (positional) | `obci_to_lsl.py:22, 40` |
| `type` | literal `'EEG'` | `:41` |
| `channel_count` | `len(channels) + impedance_channel_count` | `:30-38, 42` |
| `nominal_srate` | `self._sampling_rate` (a float) | `:23, 43` |
| `channel_format` | **NOT PASSED** → pylsl default `cf_float32` | `pylsl.py:153-155` |
| `source_id` | **NOT PASSED** → pylsl default `''` | `pylsl.py:153-155` |

**No `source_id` at all.** pylsl's own docstring (`pylsl.py:180-188`) says this is what
lets consumers recover after a producer crash. Worth *adding* in the rewrite — e.g. the
Perun32 USB device address.

Outlet — `obci_to_lsl.py:63`: `StreamOutlet(self._stream_info)`, no `chunk_size`, no
`max_buffered` → pylsl defaults `chunk_size=0` (one chunk per push) and
`max_buffered=360` seconds (`pylsl.py:380, 386-395`).

### 12.2 Stream name

`obci_to_lsl.py:145-148`:

```python
if args.stream_name is None:
    name = '{} {}'.format(self._amps[amp_id].get_description().name, amp_id)
else:
    name = args.stream_name
```

Default = `"<description.name> <amp_id>"`, e.g. `"Perun32 B Perun32 6"` **(inferred from
string composition)**. Uniqueness is checked by resolving all network streams and
comparing `stream.name()`; clash raises `NameAlreadyTakenException` —
`obci_to_lsl.py:192-198, 98-99`.

### 12.3 Channel count arithmetic

`obci_to_lsl.py:30-38`:

```python
channel_count = len(self._channels)
impedance_channel_count = 0
if self._send_impedance:
    for c in self._channels:
        if c.impedance == Impedance.PRESENT:
            impedance_channel_count += 1
channel_count_to_stream = channel_count + impedance_channel_count
```

Impedance channels are appended **after** all EEG channels, and only for
`Impedance.PRESENT`. `NOT_APPLICABLE` (e.g. `Events`, `channels_table.py:33`) and
`UNKNOWN` contribute nothing.

### 12.4 XML metadata — exact structure

`obci_to_lsl.py:45-63`:

```python
desc = self._stream_info.desc()
desc.append_child_value("manufacturer", "BrainTech")
channels = desc.append_child("channels")
for c in self._channels:
    channel = channels.append_child('channel')
    channel.append_child_value("name",  c.name)   # svarog compat
    channel.append_child_value("label", c.name)   # openvibe compat
    channel.append_child_value("unit",  'microvolts')
    channel.append_child_value("type",  'EEG')

if self._send_impedance:
    for c in self._channels:
        if c.impedance == Impedance.PRESENT:
            channel = channels.append_child('channel')
            channel.append_child_value("name",  c.name + '_impedance')
            channel.append_child_value("label", c.name + '_impedance')
            channel.append_child_value("unit",  'ohms')
            channel.append_child_value("type",  'impedance')
```

Resulting document (order exactly as written — `manufacturer` first, then `channels`):

```xml
<info>
  <desc>
    <manufacturer>BrainTech</manufacturer>
    <channels>
      <channel>
        <name>ExG_1</name>
        <label>ExG_1</label>
        <unit>microvolts</unit>
        <type>EEG</type>
      </channel>
      <!-- one <channel> per active channel, in active_channels order -->
      <!-- then, only with --send-impedance: -->
      <channel>
        <name>ExG_1_impedance</name>
        <label>ExG_1_impedance</label>
        <unit>ohms</unit>
        <type>impedance</type>
      </channel>
    </channels>
  </desc>
</info>
```

Gotchas:

- `name` and `label` are duplicated **deliberately**: `name` for Svarog, `label` for
  OpenViBE (inline comments at `obci_to_lsl.py:50-51`). The mirror-image reader in the
  same repo prefers `label`, falls back to `name`, then to `ExG{idx}` —
  `braintech_obci_core/.../drivers/eeg/lsl_amplifier.py:160`.
- **Every** channel gets `<unit>microvolts</unit>` and `<type>EEG</type>` unconditionally
  (`:52-53`) — including `Events`, which is a raw 5-bit integer bitmask
  (`channels_table.py:32-37`). Wrong label; fix it in the rewrite.
- **The impedance `<unit>` says `ohms` but the values are kΩ.** The CLI help says kOhms
  (`:176`) and the math is µV / nA = kΩ (§11.2). Off by 1000×.
- No `<acquisition>` block, no per-channel impedance *value* field, no `<filters>` export,
  no serial number. `ChannelDescription.filters` (filled with the notch b/a at
  `amplifier.py:231-233`) is **never** written to XML.

### 12.5 How samples are pushed

`push_chunk` only — `push_sample` is never called. `obci_to_lsl.py:65-79`:

```python
def push_sample_packet(self, packet: SamplePacket, gains, offsets):
    samples_integers = packet.samples
    samples = samples_integers * gains + offsets
    impedances = packet.impedance.data

    last_timestamp = packet.ts[-1]
    timestamp_to_send = last_timestamp - self._time_offset

    if self._send_impedance:
        data_to_send = numpy.concatenate((samples, impedances), axis=1)
    else:
        data_to_send = samples

    self._stream.push_chunk(ascontiguousarray(data_to_send).astype(numpy.float32),
                            timestamp_to_send)
```

**The source comment at `obci_to_lsl.py:78` claims `(channels, samples)` — it is wrong.**
The array is `(n_samples, n_channels)`:

- `concatenate(..., axis=1)` appends impedance *columns* ⇒ columns are channels
- `gains`/`offsets` are `(1, n_channels)` via `[numpy.newaxis, :]` (`:243-244`), broadcast
  across rows ⇒ rows are samples
- pylsl computes `n_values = self.channel_count * len(x)` (`pylsl.py:466`) then
  `(self.value_type * n_values).from_buffer(x)` (`:467`) — a raw reinterpretation of the
  contiguous buffer, correct only for row-major `(samples, channels)`

**Wire format: C-contiguous `float32`, shape `(n_samples, n_channels)`, sample-major /
channel-minor multiplexed.** `ascontiguousarray` is load-bearing — `from_buffer` on a
non-contiguous array throws or corrupts.

### 12.6 Timestamp handling

Offset captured **once**, at construction — `obci_to_lsl.py:27`:

```python
self._time_offset = time.time() - local_clock()
```

Applied per chunk — `:70-71`:

```
timestamp_to_send = packet.ts[-1] - (time.time()@init - pylsl.local_clock()@init)
```

`packet.ts` is in **UNIX epoch seconds**; the subtraction converts UNIX → LSL clock.
Evidence: `braintech_obci_core/.../utils/streaming_debug.py:54` computes
`time.time() - last_timestamp` and calls it "Sending delay"; and the native clock that
stamps samples is `get_high_resolution_clock()`
(`braintech-drivers-native-amplifier-lib/.../native_lib/src/Amplifier.h:128-131`), UNIX
epoch on every platform (`.../native_lib/src/Utils.cpp:24-28, 33-35, 41-49`).

Four consequences:

1. **The offset is never recomputed.** `pylsl.local_clock()` is typically a steady clock
   while `time.time()` is NTP-steered wall time, so the two drift apart over a session and
   every LSL timestamp inherits the drift. **(inferred: drift rate is platform-dependent;
   the fixed-offset code is the fact.)**
2. **Only the last sample's timestamp is transmitted per chunk.** LSL back-derives the
   rest from `nominal_srate` (`pylsl.py:454-458`). Everything
   `PerunAmpTimestampCorrecter` computed for `packet.ts[0:-1]` (§9.3) is **discarded**.
3. `pushthrough` defaults to `True` (`pylsl.py:449`) and outlet `chunk_size=0`, so every
   push flushes immediately as one chunk.
4. **No dejittering on the outlet side** — no smoothing, no postproc flags, no
   `time_correction`. Those are inlet-side only.

Note also `ts_correcter.py:123` (verbatim comment): *"taking only the different timestamp
(all samples in packet have the same timestamp)"* — **every sample in one USB transfer
shares a single timestamp**, so effective timestamp resolution is per-transfer, not
per-sample.

### 12.7 Chunk size

`obci_to_lsl.py:248` → `amplifier_peer.py:218-220`:

```python
@classmethod
def get_samples_per_packet(cls, sampling_rate):
    return 1 if sampling_rate / 32 < 1 else int(sampling_rate / 32)
```

≈1/32 s per chunk → ~32 chunks/s regardless of rate, truncated, floor 1:

| Fs (Hz) | samples/chunk | chunk period |
|---|---|---|
| 500 | 15 (`int(15.625)`) | 30 ms |
| 1000 | 31 (`int(31.25)`) | 31 ms |
| 2000 | 62 (`int(62.5)`) | 31 ms |
| 4000 | 125 | 31.25 ms |
| 8000 | 250 | 31.25 ms |
| 16000 | 500 | 31.25 ms |

### 12.8 Main loop

`obci_to_lsl.py:246-260` — single-threaded, synchronous, no queue:

```python
amp.start_sampling()
samples_per_packet = BaseAmplifierPeer.get_samples_per_packet(sampling_rate)
while True:
    sample_packet = amp.get_samples(samples_per_packet)
    streamer.push_sample_packet(sample_packet, gains, offsets)
```

**There is no latency-compensation math anywhere in the LSL path** beyond the fixed
clock-domain offset — no USB-latency subtraction, no `n/Fs` back-dating.

### 12.9 CLI

| flag | long | type | default | meaning |
|---|---|---|---|---|
| `-a` | `--amp-id` | str | — | e.g. `"Perun32 7"`; mutually exclusive with `-l`, one required |
| `-l` | `--list` | flag | — | print name / id / channels / rates |
| `-c` | `--channel-names` | str* | `[]` | e.g. `ExG_5 AUX_1` |
| `-n` | `--stream-name` | str | `None` | defaults to `'{description.name} {amp_id}'` |
| `-s` | `--sampling-rate` | **float** | `None` | 500/1000/2000/4000/8000/16000 |
| `-i` | `--send-impedance` | flag | False | append `<name>_impedance` channels |

Validation: amp id must be discovered (`:200-205`); channels must be a subset of
`current_description.channel_names` (`:208-216`); rate must be in
`current_description.sampling_rates` (`:218-224`); stream name must not already exist,
checked via `pylsl.resolve_stream()` (`:192-198`). Default rate when `-s` omitted is the
first entry of `sampling_rates` = **500 Hz** for Perun32 (`:228-232`).

Two inconsistencies worth knowing:
- `-s` is parsed as `float` (`:172`) but `device.py:195` asserts membership in a list of
  ints. `500.0 in [500, ...]` is True in Python, so it happens to work **(inferred)**. Use
  an integer in the rewrite.
- **There is no `--impedance-filter` CLI flag**, and the LSL CLI never sets
  `amp.measure_impedance` — only the streamer's own `send_impedance` (`:157, 159, 240`).
  So `-i` emits impedance channels sourced from a device that was never put into
  `config_imp_*` mode; `amplifier.py:263-267` returns `impedance = None` in that case
  **(inferred)**.

### 12.1 Peer configuration defaults

`perun32_peer.ini`:

```ini
[local_params]
sampling_rate = 500
channel_names =
active_channels =
channel_gains =
channel_offsets =

autostart = 1
autoshutdown = 1
samples_per_packet =
sample_type = FLOAT

amplifier_id =
amplifier_name =
physical_channels_no =
sampling_rates =
channels_info =

measure_impedance = 1
impedance_filter = 1
```

**Default rate 500 Hz; impedance measurement and impedance filtering both default ON** on
the peer path — `perun32_peer.ini:2, 19-20`.

`perun32_peer.py` in full — the entire Perun32 peer is 18 lines:

```python
@register_amplifier_peer                                      # :8
class Perun32AmplifierPeer(AmplifierPeer):                    # :9
    AmplifierClass = Perun32Amplifier                         # :10
    measure_impedance = bool_property('measure_impedance')    # :12
    impedance_filter  = bool_property('impedance_filter')     # :13
    def _manage_params(self):                                 # :15
        self._amplifier.measure_impedance = self.measure_impedance   # :16
        self._amplifier.impedance_filter  = self.impedance_filter    # :17
        super()._manage_params()                                     # :18
```

`bool_property` deserialises `bool(int(string))` and serialises `str(int(val))`
(`braintech_obci_core/.../utils/properties.py:192-200`) — hence the `1`/`0` ini values.

Per-parameter semantics. **Several are output-only**: the peer overwrites them from the
amplifier's description, so a value set in the ini is ignored.

| Line | Parameter | Direction | Meaning |
|---|---|---|---|
| `:2` | `sampling_rate` | in | Requested rate; silently ignored on `SamplingRateNotAvailable`, then overwritten with the amp's actual rate (`amplifier_peer.py:114`) |
| `:3` | `channel_names` | in | `;`-separated renaming of active channels; empty → defaults to `active_channels` (`amplifier_peer.py:107-110`). **The user can relabel channels** |
| `:4` | `active_channels` | in | `;`-separated subset/reorder. Empty → all channels of the model. `get_channels` also accepts digit strings as positional indices (`eeg_amplifier.py:105-106`) |
| `:5` | `channel_gains` | **out** | Overwritten from description — `PERUNAMP_GAIN` per channel |
| `:6` | `channel_offsets` | **out** | Overwritten — `-30.0` / `-60.0` / `0.0` |
| `:8` | `autostart` | in | Peer starts sampling automatically |
| `:9` | `autoshutdown` | in | Peer closes automatically |
| `:10` | `samples_per_packet` | in | Argument to `amp.get_samples(...)`. Unset → `1 if sr/32 < 1 else int(sr/32)` (`amplifier_peer.py:115-116, 218-220`) → 15 / 31 / 62 / 125 / 250 / 500 |
| `:11` | `sample_type` | **out** | Overwritten from description; default `'FLOAT'` |
| `:13` | `amplifier_id` | in | Matched against `str(dev)` = `"Perun32 <deviceAddress>"`. Empty → first device |
| `:14` | `amplifier_name` | **out** | `description.name`; source comment `# Svarog can see this` |
| `:15` | `physical_channels_no` | — | Declared but **never read anywhere in the tree**. Legacy/Svarog field; conceptually 33 |
| `:16` | `sampling_rates` | **out** | After `_manage_params` it is `[<current rate>]`, because `current_description` collapses the list |
| `:17` | `channels_info` | **out** | Per-channel dicts `name, gain, offset, idle, filters, impedance`. **This is how the impedance notch coefficients `{'b': [...], 'a': [...]}` reach the consumer** (`amplifier.py:231-233`) |
| `:19` | `measure_impedance` | in | Selects `config_imp_*` and marks channels `PRESENT` + attaches filters (`amplifier.py:224-237`). Setting it invalidates the cached description |
| `:20` | `impedance_filter` | in | Applies the `fs/4` notch to outgoing samples (`amplifier.py:268-269`). Initialised `False` in the amplifier constructor (`amplifier.py:197`) |

**(inferred)** `_set_static_parameters` (`amplifier_peer.py:46-59`) parses the same names
from a plain dict and would crash on the empty defaults (`int('')`), so that path is only
used with a fully populated config.

---

## 13. Discovery framework (context only)

Perun32 registers itself as a peer — `perun32_peer.py:8-13`:

```python
@register_amplifier_peer
class Perun32AmplifierPeer(AmplifierPeer):
    AmplifierClass = Perun32Amplifier
    measure_impedance = bool_property('measure_impedance')
    impedance_filter  = bool_property('impedance_filter')
```

`amplifier.py:172-177` answers discovery **only for `device_type is None` or `'usb'`** —
invisible to bluetooth/virtual discovery. Discovery is fail-soft: anything that raises is
logged at WARNING and skipped (`driver_discovery.py:60-63, 67-69`), so a missing libusb or
an unbound Windows driver produces a silent "no amplifiers", not an error.

Latent bug **(inferred)**: `amplifier.py:190-191` silently returns the `'old'`
24-ExG/8-AUX description if the device vanishes between listing and describing — wrong for
a v2 amp.

---

## 14. Python-side USB library (relevant to the port)

The legacy driver uses **python-libusb1 (`usb1`), pinned `1.8`** —
`svarog-streamer-development/apps/win_requirements.txt:27`,
`svarog-streamer-development/deb_package/data/requirements.txt:25`. Exhaustive grep for
`usb.core`, `usb.util`, `usb.backend`, `pyusb` across the tree returned **zero hits**.

This matters: python-libusb1 is a thin ctypes wrapper over libusb-1.0's native API, so
every call in `device.py` maps **1:1** onto the C API. The isochronous calls used
(`getTransfer`, `setIsochronous`, `getISOSetupList`, `getISOBufferList` —
`device.py:305-306, 323`) exist only in python-libusb1; pyusb has no isochronous support
at all **(inferred)**. Confirms plain `libusb_*` is the correct rewrite target.

On Windows the package bundles its own DLL and injects it into `PATH` **immediately
before** importing `usb1` — `device.py:25-26`:

```python
os.environ['PATH'] = str(Path(__file__).parent / 'bin') + os.pathsep + os.environ['PATH']
import usb1
```

The DLL is `braintech/drivers/perun32/bin/libusb-1.0.dll` (121 856 bytes). The `usb1`
PyInstaller hook deliberately pulls its DLL out of the perun32 package
(`svarog-streamer-development/apps/hooks/hook-usb1.py:1-4`) — Perun32 is the sole reason
libusb is bundled at all.

`eeg_demo/libusb-1.0.22/include/libusb-1.0/libusb.h:152` → `LIBUSB_API_VERSION
0x01000106` = **libusb 1.0.22**.

---

## 15. Ground truth from the test suite

`braintech-drivers-perun32/test/test_perun32.py` is the only place the legacy code makes
*assertions* about device behaviour. Cited as `test_perun32.py`.

### 15.1 The one hardware-free test — fixes the packet length

`test_perun32.py:12-15`:

```python
data = b'0' * SampleData.PKT_LEN * 2
packets = list(SampleData.parse_ads_data(data))
assert len(packets) == 2
```

Asserts `2 × PKT_LEN` parses to exactly 2 samples, i.e. **`PKT_LEN = 112`** (§8.1), and
that `parse_ads_data` works with `received_timestamp=None` and `get_timestamp=None`.

### 15.2 Hardware gate

`test_perun32.py:18`:
`perun_not_connected = lambda: not any(PerunAmp32Device.find_devices())`.
Every other test carries `@pytest.mark.skipif('perun_not_connected()')`
(`:21, 35, 58, 71, 86`).

### 15.3 Device-level test — `test_perun32_device` (`:22-32`)

Opens the first device, then for each of `[500, 1000, 2000, 4000, 8000]` (`:26` —
**16000 is deliberately not exercised**): set rate, `start()`, pull exactly
`sampling_rate` samples (1 second) via `get_samples()`, `stop()`.

Ground truth: **start / stop / reconfigure is repeatable on a single open handle**, and
one second of data is obtainable at each rate.

**(inferred) stale test**: `:27` calls `device.set_sampling_rate(...)`, which does not
exist — `sampling_rate` is a property (`device.py:187-196`). It would `AttributeError` on
real hardware.

### 15.4 Amplifier-level test — `test_perun32_amplifier` (`:36-55`)

The richest set of assertions in the tree:

| Assertion | Line | What it proves |
|---|---|---|
| `len(get_available_amplifiers()) > 0` | `:37-38` | discovery returns string ids |
| `amp.sampling_rate = 1000; assert amp.sampling_rate == 1000` | `:40-41` | rate round-trips |
| `amp.active_channels = ['ExG_5', 'AUX_1']` | `:42` | **arbitrary by-name subsets are legal** |
| `assert current_description.sampling_rates == [1000]` | `:44` | current description collapses to the single active rate (`eeg_amplifier.py:263`) |
| `assert len(current_description.channels) == 2` | `:45` | channel selection is honoured |
| `assert time.time() - start < 0.15` for `sampling_rate // 10` samples | `:49-51` | **latency bound: 100 ms of data must arrive within 150 ms** |
| `assert samples.sample_count == samples_per_packet` | `:52` | **exact counts — no short reads** |
| `assert samples.channel_count == 2` | `:53` | width matches selection |

The 150 ms bound for 100 ms of data is the single most useful performance target for the
rewrite.

### 15.5 Throughput and events

- `test_perun32_amplifier_fast` (`:59-68`): 8000 Hz, 10 s in 1-second packets. Throughput
  smoke test, no assertion.
- `test_perun32_amplifier_events` (`:72-83`): 8000 Hz, `active_channels = ['Events']`,
  100 s of single-sample reads, printing `"{0:b}".format(events)` on change. Ground truth:
  **Events is an integer bit-field that changes asynchronously, and a single-channel
  Events stream is valid.**
- `test_perun32_amplifier_timestamps` (`:87-99`): 500 Hz, `['Events']`, with the
  timestamp corrector *replaced* after `start_sampling` by
  `PerunAmpTimestampCorrecter(sampling_rate=500, first_correction_after_s=10,
  correction_fit_buffer_length_s=10)` (`:93-95`) — versus production defaults of 200 s
  (`ts_correcter.py:16-17`). Prints `time.time() - samples.ts[0]` and `_correction_coeff`
  once per second for 100 s. Ground truth: **device timestamps drift against host time and
  do require the linear-regression correction of §9.3.**

---

### 15.6 Minimal reference program

`device.py:397-410` — the most useful minimal reference for a rewrite:

```python
d = list(PerunAmp32Device.find_devices())[0]
d.open()
d.sampling_rate = int(sys.argv[1])
d.measure_impedance = 'impedance' in sys.argv
d.start()
for s in range(d.sampling_rate * 10):
    samples = d.get_samples()
d.stop()
```

Invoked as `python -m braintech.drivers.perun32.device <rate> [impedance]`.

---

## 16. Cheat sheet for the C++/libusb rewrite

**Identify** on the (VID, PID, bcdDevice) triple, never VID/PID alone (§1.1). Ignore
`PerunAmp32Device.VENDOR_ID/PRODUCT_ID` — dead code (§1.2).

**Topology**: non-composite; interface 0 only; alts 0=off, 1=ctrl, 3=iso(16 kHz only),
4=iso(all other rates), 2 unused. EP `0x06` bulk OUT (commands), `0x88` bulk IN
(responses), `0x82` iso IN (data, 450 B/packet). Ctrl buffer 512 B. Never call
`set_configuration`.

**Open**: open → `detach_kernel_driver(0)` ignoring failure → `claim_interface(0)` →
`set_alt(0)` → poll `CTRL 0xC0 0xB0 0 0` until a 9-byte reply with `[0]==0x10 &&
[1]==0xA5`, 300 ms interval → `set_alt(1)` → send `check`.

**Start**: `pwr_on` (×3 retry, 50 ms, verify with `check`, alt bounce on failure, 150 ms
settle) → `init` → `stop` → `config[_imp]_<rate>` → `get_time` → `start` → `set_alt(3 if
rate==16000 else 4)` → submit 8 iso transfers × 32 packets × 450 B, timeout 100 ms.

**Stop**: stop iso → `set_alt(1)` → `stop` → `pwr_off`.

**Sample packet**: 112 B = 4 B header + 4 ADCs × (1 status + 8 ch) × 3 B big-endian
signed-24. Header: bytes 0..2 = 24-bit LE µs timestamp, byte 3 = events XOR `0x0F`.
Sign-extend `if v >= 2^23: v -= 2^24`. Concatenate all completed iso packets of a
transfer *before* splitting into 112-byte samples.

**Scaling**: `µV = raw * (0.43 / 2^24) * 1e6 + offset`; offset `-30.0` ExG, `-60.0`
AUX/GSR.

**Rates**: 500/1000/2000/4000/8000/16000. Impedance = send `config_imp_*` instead of
`config_*`; impedance in kΩ via the pipeline in §11.2.

**Control sequences**: 19 static blobs. Ship them **byte-exact** from `ctrl_seq.h` —
including the five malformed bytes (§5.8). The stream is bit-banged ADS1299 SPI in a
2-bits-per-byte nibble transport (§5.3); you only need the encoding if you want to
*generate* configs rather than table-lookup. `stop` doubles as an ADS1299 presence test
(expects device ID `0x3E`, §5.4). Gain (12), channel enable (all on), bias/DRL (off) and
test signal (absent) are all fixed — not configurable through this protocol (§5.10).

**Clock**: `get_time` once before `start`; device counter is 24-bit µs, wraps every
16.777216 s; bump the offset on a backwards step.

**Windows**: libusbK service; interface GUID `{C948C1F3-8E37-9553-4B27-4F91CF750F8F}`.
**Linux**: `libusb-1.0-0` plus the udev rule in §1.6. **macOS**: unsupported by the
original.

**Firmware loading**: not needed for a working unit. See §2 only if a bare `04B4:8613`
with `bcdDevice != 0xEE00` appears.

---

## 17. Known defects in the reference code — do not port

| Where | Issue |
|---|---|
| `device.py:128-129` | `VENDOR_ID`/`PRODUCT_ID` are dead code; using them finds no modern amp |
| `amplifier.py:90` | `ImpedancePeakFilter()` constructed with no sampling rate — runs at the 128 Hz default (§11.2) |
| `amplifier.py:190-191` | Falls back to the `'old'` description if the device disappears mid-discovery |
| `amplifier.py:170` | `PHYSICAL_CHANELL_COUNT` — typo in the original name |
| `amplifier.py:330` | `_active_channels_set` calls `super()._sampling_rate_set(active_channels)` — the wrong base method, passing a channel list where a rate is expected. Silently harmless: the base method is a no-op (`eeg_amplifier.py:221-223`) |
| `amplifier.py:101-104, 130` | `self._buffer` is not created for `sampling_rate <= 1500`; `len(self._buffer)` can raise `AttributeError` on the first packet (§11.2) |
| `amplifier.py:256-257` | `_get_samples` pulls one `SampleData` at a time from a `Queue` with a 30 s timeout, in a Python loop — the main throughput bottleneck a C++ port removes |
| `device.py:105, 114-116` | The four per-ADC status words (incl. hardware lead-off flags) are parsed and then discarded |
| `test_perun32.py:27` | Calls `device.set_sampling_rate(...)`, which does not exist |
| `imp_bandwidth.py:25` | Rescales `w` with `f * 2 / np.pi` while every other site uses `(f/2)/np.pi` (harmless — `w` unused) |
| `imp_bandwidth.py:103` | `visualise2` references undefined globals `scale`, `offset`; would crash if called |
| `setup.py:9-13` | `scipy` is imported (`amplifier.py:10`, `imp_bandwidth.py:1-2`) but missing from `install_requires` |
| `obci_to_lsl.py:27` | Clock-domain offset captured once at init, never refreshed — LSL timestamps inherit wall-vs-steady-clock drift (§12.6) |
| `obci_to_lsl.py:70-71` | Only the last sample's timestamp per chunk is sent; all per-sample drift correction is discarded |
| `obci_to_lsl.py:52-53, 61-62` | `Events` mislabelled `microvolts`/`EEG`; impedance mislabelled `ohms` when values are kΩ |
| `99-perun32.rules` | Uses deprecated `NAME=` (ignored for non-block USB devices on modern udev; `SYMLINK+=` is the modern form) and has no `SUBSYSTEM=="usb"` match |
| `eeg_load.cc:83` | VLA `uint8_t buf[length]` (2704 B on stack) — GNU extension, invalid in ISO C++/MSVC |
| `eeg_load.cc:193-195` | `bool status;` uninitialised, passed by reference, then discarded |
| `eeg_load.cc:188,199,204,276` | All firmware-load failures still exit with status 0 |
| `eeg_load.cc:262` | Matches `04B4:8613` without checking `bcdDevice` — re-flashes a good unit |
| `eeg_load.cc` (whole file) | No delays anywhere; relies entirely on retry loops |
| `eeg_demo/Makefile:2` | `all: eeg_demo_2` but only `eeg_demo.cc` exists — `make` fails out of the box |
| `eeg_demo.cc:629` | `usleep(100000000)` (100 s) at the end of `main` |
| `eeg_demo.cc:103,125,129` | `libusb_close` called inside helpers *and* by the caller on some paths — double-close risk |
| `eeg_load.cc:241`, `eeg_demo.cc:595` | `libusb_set_debug` deprecated since libusb 1.0.22 — use `libusb_set_option(ctx, LIBUSB_OPTION_LOG_LEVEL, …)` |

---

## 18. Not applicable: `perun8-rpi`

`perun_lsl_driver_OLD/perun8-rpi/` is a **different amplifier**: Perun 8, a wireless
8-channel headset reached through an **FTDI** USB dongle (`libftdi1`), fixed 500 Hz,
channels `P3, Cz, O2, P4, C3, O1, Pz, C4` — `perun8-rpi/README.md:1-4, 33-38`,
`perun8-rpi/src/perun/PerunAmplifier.h:20, 23, 86`. It shares no USB protocol with
Perun32. The only shared code is `perun_timestamp_correcter.py` (§9.3).

Likewise `braintech-drivers-perun8/braintech/drivers/perun8/resources/99-perun.rules:1-2`
matches on FTDI string descriptors, not on numeric IDs — unrelated to Perun32.

---

## 19. Open gaps

- `braintech.obci.signal_processing` (source of `Impedance` and `SamplePacket`, imported
  at `amplifier.py:14`) is **not present in this tree**. Only the `Impedance.PRESENT` /
  `UNKNOWN` / `NOT_APPLICABLE` enum members and the `Impedance(ids=…, data=…)` /
  `SamplePacket(samples, timestamps, impedance=…)` constructor shapes are recoverable, from
  their use sites.
- The four per-ADC 24-bit status words are parsed but never interpreted anywhere (§8.4).
- **Resolved:** the 167/191-byte `config_*` blobs are no longer opaque — the nibble
  transport and every ADS1299 register write are decoded in §5.3-5.10. What remains
  unknown there: which nibble replica the hardware latches for the five malformed bytes
  (§5.8), the meaning of control byte `0x63` in `check`, what the `0xfe`-masked status bit
  reports, and what `0x66` strobes.
- Whether the two SPI targets really drive 2-chip daisy chains — the only reading that
  reconciles 8 `CHnSET` writes per target with 32 channels — is **inferred, not proven**.
- Who configures `CONFIG3`, the reference buffer, and the bias/DRL amplifier. The host
  never writes them (§5.10). Either on-board firmware does it out of band, or the board
  handles it in discrete analog. **Unknown.**
- Why `PERUNAMP_GAIN` implies a 0.43 V full-scale span while `CHnSET` says PGA gain 12
  (§10.1). Extra analog scaling or a non-standard VREF; **unconfirmed**.
- Endpoint `wMaxPacketSize` and `bInterval` are not documented in any source file; they
  were recovered only by decoding `eeg_stage_3` (§2.4, §3.2). A rewrite should read the
  configuration descriptor at runtime rather than hardcoding them.
