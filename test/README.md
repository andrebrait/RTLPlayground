# Host unit-test harness

Compile and test individual firmware translation units on the build host with
**gcc + AddressSanitizer + UBSan** — no SDCC, no flashing, no hardware. This is
the fast inner loop for the logic-level bugs in `../../NOTES/08-findings.md`
(parser, line editor, HTTP header, DHCP): edit → `make` → see red/green in
seconds instead of a minutes-long flash-and-reboot cycle.

Node.js is also required for `test_config_merge.js`, which exercises the web
interface's configuration merger using only Node's built-in modules.

## Run
```
cd test
make            # build + run all tests (ASan/UBSan on)
make clean
```
Exit status is non-zero if any check fails, a sanitizer trips, or the watchdog
fires — so it drops straight into CI.

The asset-packing regression test also needs Python 3, zlib development headers,
and GNU argp (provided by glibc on Linux).
It runs the real `fileadder` executable against mixed raw and compressed files.

## How it works
- **`sdcc_shim.h`** (force-included) erases SDCC 8051 keywords (`__xdata`,
  `__code`, `__banked`, …) so firmware sources compile under host gcc. It changes
  no logic — the code under test is byte-for-byte the firmware source.
- **`hw_mock.c` / `hw_mock.h`** simulate the ASIC edge: a flat register file
  behind `reg_read`/`reg_write` and the `SFR_DATA_*` registers, with a table
  engine that performs a VLAN or L2 operation the moment `TBL_CTRL` is written,
  fetches a MIB counter on `STAT_GET` and drops entries on `L2_TBL_FLUSH_CTRL`.
  Nothing ever reports busy, so a polling loop runs once. The header states the
  VLAN and L2 entry layouts independently of the firmware, so a test can hold
  what `rtl837x_port.c` writes against what `page_impl.c` reads.
- **`env_tables.c`** carries the globals and leaf calls those two modules link
  against; **`stub/`** stands in for the two headers only a firmware build
  generates, so the harness needs no SDCC build first.
- **`support.c` / `support.h`** mock the hardware edges: the 16-byte serial ring
  (`sbuf`), the command/history buffers, and the character-output sink
  (`write_char` etc.). Buffers are sized **exactly** as on target, so ASan
  redzones catch the same off-by-one overflows the 8051 hits.
- Builds define **`RTLP_HOST_TEST`**, which hides the firmware's libc-named
  prototypes (`memset`/`strlen`/…) in `rtl837x_common.h` so they don't clash with
  glibc. Argument order matches libc, so on-host callers transparently use the C
  library. This guard is compiled out of normal firmware builds — zero on-target
  effect.
- A **SIGALRM watchdog** (`watchdog_arm`) turns an infinite-loop bug into a fast
  test failure instead of a hung runner.

## Current coverage
| Test binary | TU under test | Findings exercised |
|-------------|---------------|--------------------|
| `test_cmd_editor` | `cmd_editor.c` | **C4** — full-line hang + `cmd_buffer` 1-byte overflow; basic entry & backspace regressions |
| `test_port_tables` | `rtl837x_port.c` | VLAN entry layout and round trip, PVID register sharing, static multicast and management entries, per-port flush, trunk membership and hash seed |
| `test_page_json` | `httpd/page_impl.c` + `rtl837x_port.c` + `rtl837x_pause.c` | `/vlan.json` (members and PVIDs as physical port lists), `/vlanlist.json`, `/l2.json` (walk, wrap marker, paging inside `outbuf`, CPU as port 0), 64-bit counters and link names in `/traffic.json`, pause flags (`fc`) and EEE flags (`eee`) in `/ports.json` (including 5G/10G abilities and logical port 8 activity in JSON and CLI), `/counters.json`, the uptime in `/information.json`, what `port <n> fc on|off` writes |
| `test_rtl837x_phy` | `rtl837x_phy.c` + `rtl837x_pause.c` | the pause advertisement `port <n> fc on|off` leaves in the PHY, kept across every speed and duplex change, and refused on an SFP port |
| `test_metrics_fdb`, `test_metrics_fdb_836x` | `metrics_fdb.c` + `metrics_dump.c` + `metrics.c` + `metrics_tcp.c` over `uip/uip.c`, both families | `GET /mib`: every counter of every port, a slow reader with a lost segment, a disconnect, a counter that cannot be read, 404. `GET /fdb`: full and empty table, a slow reader, a disconnect in mid-stream, a client that vanishes, a table that stops answering, 404, and the learned-entry gauge |
| `test_httpd_tx` | `httpd/httpd.c` + `uip/uip.c` | a GET of a static file against a client that moves its receive window: ACK accounting, continuation chunks out of flash, retransmission |
| `test_storm` | `rtl837x_storm.c` + `rtl837x_meter.c` | meters handed out from the top and given back, a limit kept on its meter, refusal when none is free |
| `test_lacp` | `rtl837x_lacp.c` | state machines against a simulated 802.3ad partner: convergence, mis-cabling, expiry, re-election, two groups, delivery by trap |
| `test_lacp_836x` | `rtl837x_lacp.c` + `rtl836x_port.c` + `rtl837x_trap.c`, RTL836x build | the same machines over the RTL8370N's two fixed groups and a register-file model: convergence into the `PORT_TRUNK_GROUP_MASK` nibbles, timeout, the RMA trap action, refused cross-bank/CPU/third-group candidates leaving every state and register alone |
| `test_stp_836x` | `rtl837x_stp.c` + `rtl836x_port.c` + `rtl837x_trap.c`, RTL836x build | native state fields, CPU mapping, excluded-port forwarding, automatic recovery, BPDU construction/parsing, root path cost, carrier changes, guard and both fixed LAG entities |
| `test_l2_flush_836x` | `rtl836x_port.c`, RTL836x build | a modelled flush engine removes only the selected port's dynamic entries; static and other-port entries survive, CPU mapping, invalid ports and bounded busy/completion waits |
| `test_div_small` | `div_small.c` | `div16_small()` against C for every 16-bit value and divisor 2-16, `u16_to_dec()` for every 16-bit value, `div_small()` on 64-bit values |
| `test_ntp_time` | `ntp.c` | `ntp_split()` against `gmtime()` for every day of the 32-bit range (leap years, weekday), `ntp_print_offset()` for every offset from -14:00 to +14:00 |
| `test_fileadder.py` | `tools/fileadder.c` | Mixed compressed/raw assets, empty files, equal-size compression, already-compressed files and the root alias |
| `test_lldp_tx` | `rtl837x_lldp.c` | emitted Port ID subtype and physical mapping, TTL 120/0, selected-port/all-port shutdown, bridge capabilities, management IPv4 bytes and omission at 0.0.0.0, optional capabilities switch |
| `test_acl` | `rtl837x_acl.c` + `rtl837x_acl_cmd.c` + shared storm/meter modules | rule encoding, trailing ingress ports, meter ownership conflicts and rollback |
| `test_config_merge.js` | `html/app.js` configuration merger | parent/child replay order, cascading removal, selector disables and ACL-before-storm reservation order |

The L2 frontend deletion regression runs separately with `make -C test l2-delete`.
It requires Node.js, without additional packages, and checks rejected, successful
and failed deletion requests against the production renderer.

The MAC-table loader regression runs separately with `make -C test l2-load`.
It requires Node.js without extra packages and checks incremental loading of
4096/4160-entry tables, short pages, wrap and empty termination, overlapping
requests, cancellation, retry and sparse indices.

The L2 frontend deletion regression `test_l2_delete.cjs` runs with the suite and
alone with `make -C test l2-delete`. It requires Node.js, without additional
packages, and checks rejected, successful and failed deletion requests against the
production renderer.

## Adding a test for another module
1. Write `test_<module>.c` with `main()` driving the module's entry points and
   `CHECK(cond, msg)` assertions.
2. Add any missing mocked symbols to `support.c` (only what the linker asks for).
3. Add a target in the `Makefile` listing `test_<module>.c support.c ../<module>.c`.
4. If the module calls a firmware libc-name (`memcpy`/`strcpy`/…), it will use the
   C library on host (compatible arg order); provide a `fw_*`-style mock only if
   the semantics differ in a way the test cares about.

Good next targets (pure logic, high finding density): `cmd_parser.c` (C6/C8),
the HTTP header parser in `httpd/httpd.c` (S1), `dhcp.c` (S5).
