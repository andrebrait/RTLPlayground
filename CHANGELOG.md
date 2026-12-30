# Change Log

## [0.x] - 2026-xx-XX

## Added

- Devices
  - Support the POE Plus S604GTP-2SX-SL (PCB marking `Hasivo RTL-4GT-2S+ V1.04`), an
    RTL8372 based 4x2.5G PoE + 2xSFP+ switch. The power LED (SYS LED, pad 28) is
    active-high on this board and is flipped in the board's init hook. PoE works
    standalone but is not configurable, the per-port PoE LEDs and the reset
    button do not work. New machine target `MACHINE_S604GTP_2SX_SL`, see
    `doc/devices/RTL-4GT-2S+_V1.04.md`.
  - Support the hongyavision HYWS-SGT0204S (PCB marking `2G5F4_10G2_V1.01`), an
    RTL8372 based 4x2.5G + 2xSFP+ unmanaged switch with a 512 KB Bright Moon
    `T25S40` flash. It is a sibling of the KP-9000-6XH-X2 (2M-PCB43-V1.1) with
    the two SFP+ cages wired the other way round (physical 5 is on SDS1,
    physical 6 on SDS0), no reset button fitted, wrong silkscreen labels on the
    serial header, `LED_GLB_IO_EN` bit 6 has to be set for the port LEDs to
    work, and the fitted T25S40 cannot be read in DIO mode on this board, so the
    target selects single-IO flash reads (`flash_sio`). New machine target
    `MACHINE_2G5F4_10G2_V1_01`, see `doc/devices/2G5F4_10G2_V1.01.md`.
  - Experimental support for the TP-Link TL-SG108PE V5, an RTL8370N
    based 8-port gigabit switch with PoE on ports 1-4 (`MACHINE=TPLINK_TL_SG108PE_V5`,
    `RTL8370_DUMP=<flash dump>` for the PHY patch). The image sets up the switch,
    PoE, the NIC and the web UI. Native hardware MIB counters feed the dashboard,
    Statistics details and CLI: packet totals sum unicast/multicast/broadcast
    counters with 64-bit carry; error columns specifically count TX excessive
    collisions and RX FCS errors, not all errors. Details expose all 58 native
    per-port counters (64-bit octets, otherwise 32-bit) without fabricated queue
    counters. Busy/reset/selector failures and unsupported MAC occupancy are
    unavailable (`null` in JSON, `-` in the UI, `n/a` in the CLI).
    Native port controls support PHY enable/disable, auto-negotiation, advertised
    10/100 Mbps modes and duplex, gigabit full duplex, and read-only `port show`.
    Speed selection retains auto-negotiation and preserves pause/master settings.
    The UI hides unsupported 2.5G controls; custom advertisements are
    displayed without silently replacing them. Saved duplex changes retain the
    speed command they modify.
    EEE and flow control use the shared Ports page and `/ports.json` fields:
    EEE sets native PHY advertisement and MAC capability for 100M/1G, and
    `port <port> fc on|off` sets symmetric pause, both reporting negotiated state;
    the link partner's EEE abilities remain unavailable. EEE is on by default for
    100M and 1G; a saved `eee off <port>` turns it off. The PoE switch sits in
    the same row, shows n/a on ports without PoE and is sent only when it changes.
    GPIO-backed PoE administration is available for physical ports 1-4 through
    `poe port <port> on|off`, the Ports page, dashboard indicators and port details.
    The UI distinguishes permission to supply PoE from actual power delivery,
    which the switch cannot measure. PoE-only changes do not restart the
    Ethernet PHY or touch the controller reset.
    LLDP sends and receives on the RTL836x: the NIC is the switch's port 10, so
    it is now the CPU port and per-port LLDP frames leave only their own port, and
    the RX descriptor's ingress port tells which port a neighbour is on. A PD that
    announces 802.3 Power via MDI or LLDP-MED power shows af or at, its class and
    requested power on the LLDP page and in the port details. The optional
    802.1 Port VLAN ID and 802.3 MAC/PHY Status, Link Aggregation and Maximum
    Frame Size TLVs are sent; Link Aggregation reports whether the port is in a
    static LAG. The maximum frame size warning on the LLDP page
    works as on the RTL837x. LLDP is trapped to the NIC on chip port 10 while
    enabled; `lldp off` restores forwarding between the front ports.
    802.1Q VLANs work as on the RTL837x: the `vlan`, `pvid` and `ingress`
    commands, `/vlan.json`, `/vlanlist` and the VLANs page. At boot every port is
    an untagged member of VLAN 1 with PVID 1. Configured VLANs include the CPU
    as a tagged member, retaining the ingress VID through the native NIC.
    Management defaults to VLAN 1 and can be changed through `vlan <VID> mgmt`
    or the VLAN editor. The shared receive path filters both management IPv4
    and ARP; control protocols remain independent of that filter.
    `vlan 0 mgmt` disables receive filtering and sends management untagged in
    the CPU port's PVID, VLAN 1. Host regressions cover RX/TX tagging, ingress
    isolation, ring wrap, truncated tags and egress-field preservation.
    VLAN isolation was checked on an earlier untagged-management build;
    management VLAN support has not yet been validated on hardware.
    Port isolation works as on the RTL837x: the `isolate` command,
    `/isolation.json` and the Port isolation page.
    The maximum frame size works with the `mtu` command, `/mtu.json` and the
    Ports page, but the chip holds only two lengths (MAX_LEN_CFG0 and CFG1) for
    all ports, so a third different length is refused.
    Port mirroring works with the `mirror` command, `/mirror.json` and the
    Mirroring page, but the chip has one source set for both directions, so the
    mirrored ports must all be mirrored RX and TX, or all RX only, or all TX only.
    Static link aggregation works with the `lag` and `laghash` commands,
    `/lag.json` and the Link aggregation page, but the chip has two fixed groups,
    ports 1-4 and ports 5-8, that share one hash, so `lag 1` and `lag 2` take
    ports from their own range only and `laghash` sets the hash for both. A
    member's PVID goes to the whole group.
    LACP runs on the same two groups with `lag <n> lacp <port>...`, `lacp show`,
    `lacp off`, `/lacp.json` and the LACP mode of the Link aggregation page.
    The candidates must be ports of the group's own range, otherwise the
    command is refused without changing the group's LACP or static settings. Only
    ports that negotiated with one partner system become members in the chip, so
    until a partner answers, they stay ordinary links; `/lag.json` shows the
    members the chip holds, not the candidates. The LACPDUs reach the CPU by the
    reserved multicast trap for `01:80:c2:00:00:02`.
    STP/RSTP uses the native MSTI0 state fields, port status and dynamic-only FDB
    flush. Per-port STP off keeps ordinary forwarding, including during startup.
    A hardware test verified blocking, learning and timed forwarding on port 3
    while excluded ports stayed forwarding; blocked-port BPDU delivery and
    multi-bridge interoperability remain unverified.
    The refreshed timer integration was also exercised on hardware: automatic
    edge recovery, clock progression, LLDP reception and the native port/LAG UI
    passed, with the saved configuration unchanged.
    The MAC table uses the native LUT with the existing table page and paginated
    `/l2.json` rows. Exact-index deletion preserves the full lookup key and
    protects the switch's own MAC. Bounded busy failures report unavailable
    data rather than a fabricated empty table; deletion failures leave the UI row.
    Native host tests cover SRAM/CAM indices, CPU mapping, LAG association,
    pagination, key-preserving deletion and busy refusal.
    Build `58a99c49` listed 52 live entries across three pages; the browser later
    rendered 63 with correct front-panel and CPU labels. Deleting the switch's
    own MAC was refused. Deleting one learned neighbour removed only that entry,
    a repeat deletion was refused, and normal traffic relearned it after 7.2 s.
    The test made no link or PoE changes; the saved configuration was unchanged.
    Full-capacity coverage is a host/browser-fixture test, not a silicon table-fill
    test.
    Native bandwidth and storm control use 8-kbit/s steps from 8 to 1000000
    kbit/s on the eight front ports. Storm control supports kbit/s only; PPS is
    refused. Host tests cover limits, retained meter modes, packed fields and
    calibration preservation. Hardware checks cover port-3 readback, invalid
    requests, browser Apply and rate-dependent egress delay; calibrated ingress
    and storm throughput remain unverified.
    Native IGMP uses the validated shared parser with native traps and IPv4
    multicast LUT entries through `igmp on|off|show`. Host tests cover native
    RX headers, retained state, membership updates and bounded failures.
    Hardware checks verified real IGMPv3 join/leave, unknown-group filtering,
    representative link-local multicast flooding and unchanged saved settings.
    Cross-port listener forwarding and post-leave filtering also passed.
    Existing first-record IGMPv3 behavior and IP-based (not VLAN-specific)
    groups are retained.
    Native `port <port> cabletest [show]` uses the RTL8370N's RTCT result
    addresses without overriding the port's admin state.
    Host tests cover fault decoding, distance conversion, stale completion,
    timeout cleanup and concurrent admin changes. The raw length word changes
    in steps of 64, and pairs B and D read 64 higher than A and C. As on the
    RTL837x, the distance is a zero offset and scale fitted on open cables:
    nominal 0 m (a camera adapter), 2 m, 3 m and 10 m on physical port 5 read
    0.0 to 0.2 m, 2.0 m, 2.9 m and 10.0 m on every pair. One raw step is
    about 0.9 m. A healthy 1G link reported `ok` on all four
    pairs. During each test the link went down and recovered at its previous
    speed within 7 s. PHY settings and the saved configuration were unchanged.
    Shorts and impedance mismatches are untested against real faults, and the
    result of a pair unused by a 100M link is undefined.
    Temperature remains unavailable without a verified sensor mapping.
    The SNMP agent and Prometheus exporter build with `SNMP=1` and `PROMETHEUS=1`:
    counters come from the native MIB, link, speed and admin state from the port
    status and PHY registers. Interface errors are summed from native counters as
    the Linux rtl8365mb driver does; there is no SoC temperature metric. A full
    SNMP walk and repeated scrapes ran on the switch without a reset.
    Hardware checks passed for standalone boot, DHCP, ping, web login, settings
    persistence, web firmware updates and increasing native packet/byte counters
    on the live network. Port 1 negotiated 10M full, 100M half/full and returned
    to Auto after disable/enable; the uplink stayed at 1G. Pause advertisement
    and negotiated off/symmetric/TX-only states were checked on hardware.
    Build `32a33d74` also passed live PoE UI checks: toggling physical port 2
    changed only GPIO 5, its link dropped, and 100M link plus incoming camera
    traffic resumed after re-enabling it. Other PoE ports and the uplink were
    unchanged; saved configuration and GPIO state were preserved.
    EEE configuration readback passed on ports 1 and 2; neither negotiated LPI
    with its peer. A later manual check showed EEE active on two ports, so
    negotiation works with capable peers. One HTTP status request
    timed out during pause renegotiation; the instrumented follow-up completed
    normally. Browser DOM and action checks passed; screenshot capture timed out.
    `make -C installer MACHINE=TPLINK_TL_SG108PE_V5` builds an upgrade file for
    TP-Link's stock web interface: the existing installer with TP-Link's header
    magic and marker and the RTL8370N reset. The build refuses a firmware image
    for another board. A stock unit running TP-Link 1.0.1 Build 20260330
    accepted it through the web interface ("Image OK") and rebooted into
    RTLPlayground with its own factory MAC.

- Web UI
  - Compress the embedded assets (minify + gzip) and switch to a single-page layout. #315
  - Replace the multi-page UI with a themed single-page app: light, dark and Selenized themes following the browser by default,
    English, Japanese and Chinese, save to flash merges the command log into the startup config and verifies the write,
    firmware images are checked in the browser before upload. #429
  - Ports page: flow control and EEE sit next to the other port settings, each as a switch with its
    state (TX/RX, Active, Inactive or Off); ⓘ buttons show what the port and its link partner
    advertise, and the link speed is shown in the colour of the port strip. One Apply button sends
    the changed ports, listing the commands first, and leaving with unapplied changes asks first.
    Devices learned moved to the Statistics page. The separate EEE page is gone.
    EEE details include 5G and 10G abilities for external copper PHYs; SFP ports remain n/a.
- Commands
  - `port <port> fc on|off` advertises 802.3x pause on a copper port, or not.
    The choice survives later speed and duplex changes.
  - `port <port> fc` and `eee on|off` leave the link up when the port already has that setting.
    `eee on <port> 100m` now also stops advertising 2.5G and 5G EEE.
- SNMP
  - Bounded GETBULK walks, interface administrative state, aliases, error counters
    and 32-bit multicast/broadcast counters for the optional read-only agent.
  - Configure the manager IP/CIDR, community and agent state directly in the Web UI,
    with masked credentials, Apply/Refresh controls and the existing Save to flash flow.
- UniFi (work in progress, build with `UNIFI=1`)
  - AES-128-GCM with the 16-byte IV that UniFi inform packets use, forward cipher only,
    in BANK5. It processes a message in steps, so the main loop can encrypt a few blocks
    per pass. `unifi selftest` decrypts a captured controller reply, checks its tag and
    times the cipher on the switch.
  - Inform client. `unifi inform http://<host>[:<port>][/<path>]` sets the controller
    (default `http://unifi:8080/inform`) and `unifi on` starts informing every 10 s
    over its own TCP connection, encrypted with AES-128-GCM under the default key.
    The switch reports itself as a `USWED36` (RTL837x) or `USL8LP` (RTL836x) and
    shows up in the controller as waiting for adoption. `unifi` shows the state and
    the last reply. The inform leaves out the netmask: with it, a controller in the
    same subnet (UniFi Network 11.1.50) adopts over SSH, which the switch lacks.
  - Adoption. Adopt in the controller hands the switch its authkey, and the switch
    informs with it from then on and echoes the controller's `cfgversion`. Both are
    kept in two flash sectors of their own, so they survive reboots and firmware
    updates through the web interface. Writing a whole flash image with a
    programmer erases them. The
    controller's `noop` sets the inform interval. Forget in the controller, or
    `unifi forget`, returns the switch to the default key. The switch does not
    apply the controller's settings yet.
  - Port table. Every inform reports each port by its front-panel number: link,
    whether it is enabled, speed, supported speeds, media and byte and packet
    counters. The controller shows the ports and their traffic rates. The inform also
    lists the LLDP neighbours, marks the uplink (the port towards the gateway) and lists
    each other port's MACs, its LLDP neighbours and the addresses the switch learned
    there, so the controller can draw the topology with the clients, and on boards
    with PoE ports whether PoE is permitted on each; power is not measured.
  - LLDP describes the switch as a UniFi one while UniFi is on: the system description is
    the reported model and version, such as `USW-Lite-8-PoE, 7.5.15.17146`.
  - UniFi page in the web interface: turn informing on or off, set the inform URL
    (kept by Save to flash), and see the model and firmware version the switch
    reports, its adoption state and its last exchange with the controller.
  - Firmware upgrades offered by the controller are acknowledged: the switch
    reports the offered version from then on, kept in flash, so the controller
    stops offering it. Nothing is downloaded or installed.
  - The controller's settings are applied by area: `unifi apply` takes any of `vlans`,
    `ports`, `lag`, `stp`, `igmp`, `jumbo` and `mirror`, or `all` or `none` (the default).
    In an applied area the controller's settings replace that area's lines in
    `config.txt`, which the switch writes itself, and only the commands that change
    something run. The switch reports the matching capabilities for the selected areas.
    The management VLAN's lines, the uplink's native VLAN, port and VLAN names, per-port
    STP, and link, EEE and flow control on SFP ports are left alone. The cfgversion is
    reported once the settings are applied and written, so an interrupted apply gets them
    again. A selection change makes the controller send its settings again.

## Changed

- LLDP sends the switch MAC as the Port ID on every port, as lldpd on OpenWrt and UniFi
  access points do, and always sends a Port Description: the port name, or `Port N` for a
  port without one. The Port ID used to be `Port N`.
- Move Prometheus exporter settings into System → Services.
- The Prometheus exporter answers `GET /fdb` with the whole unicast MAC table as text, and
  `/metrics` reports the number of learned addresses of each port on RTL837x.
- The Prometheus exporter answers `GET /mib` with the hardware counters of every port in
  binary, a small fraction of the size and time of `/metrics?mib=1`.
- The Prometheus exporter serves `/metrics` on its own TCP port, 9100, next to
  the web server on port 80, so a scrape and the web interface run at the
  same time.

- Devices
  - The TL-SG108PE V5 board definition is named after its PCB marking: `machine/pcb/2060500741.c`,
    which `MACHINE=TPLINK_TL_SG108PE_V5` selects, documented in
    `doc/devices/2060500741.md`. The web UI and `/information.json` report the PCB as `2060500741`
    instead of `unknown`. `tools/check_device_docs.py` accepts RTL8370 as `MACHINE_CHIPSET`.
- Web UI
  - The web session expires after one hour without a request (was 200 seconds). The UI stops
    polling while its tab is hidden, so with 200 seconds switching tabs for a few minutes logged
    you out. `session <seconds>` still sets it.
  - Saving to flash leaves out `port <n> on|off`, `eee on|off <n>`, `port <n> lldp permit|block`
    and `lldp on|off` when their last line sets what the switch starts with, together with every
    earlier line for that setting, so switching a setting back lets the default apply again. The
    defaults are build-time values in `machine_defaults.h`, which a build may override with `-D`;
    the boot code sets them and `/defaults.json` reports them. Flow control, MTU, SFP ports, and
    lines that speed, duplex or qualified `eee` lines depend on are always kept. EEE commands on
    mixed-speed boards are also retained because boot and CLI advertisement defaults differ.
  - Reuse the JSON string appender to reduce BANK1 code usage without changing responses.
    The appender is shared in the common area, so the STP pages in BANK4 and the HTTP
    responses in `httpd.c` use it too.
  - Rename the Prometheus section to Metrics, keeping the toggle labelled Prometheus exporter.
  - Place LLDP warnings beside the affected maximum frame size, aggregation state
    and chassis ID. Open warning details for local and advertised values; read
    existing MTU and LAG endpoints on demand without changing firmware defaults.
    Closing a warning restores keyboard focus to the correct neighbour even when
    multiple neighbours share a physical port and the table refreshes.
  - The LLDP neighbour table shows each neighbour's link from its 802.3 MAC/PHY
    Status TLV: the MAU type, such as 1000BASE-T FD, and whether
    auto-negotiation is on. `/lldp.json` has them as `mau` and `aneg`, and
    `lldp show` prints `mau <type>`, followed by `auto` when it is on.
- HTTP
  - `/ports.json` carries the flow control (`fc`) and EEE (`eee`) state of every port; `/eee.json` is gone.
  - The chip port of each front-panel port moved from `logPort` in every `/status.json` entry to one
    `logPort` array in `/information.json`.

- Time
  - The uptime in seconds (sessions, NTP, the reset button) is counted in XDATA instead of
    `RTL837X_REG_SEC_COUNTER`, so it no longer depends on SerDes 0 being on.
  - The SNTP client moved from BANK3 to a fifth code bank, BANK5, which uses the
    free flash at 0x34000-0x3FFFF below the web pages.

- HTTP
  - `/cmd_log_clear` answers with an empty 200 instead of the MTU table.

- Serial
  - Waiting for the UART to take a character gives up after a bounded time, and a
    UART that timed out once is no longer written to, so a UART that does not run
    cannot hang the firmware.

## Fixed

- Experimental TL-SG108PE V5 console
  - Execute the vendor settling delays before polling switch-register commands. Stop further
    register and NIC DMA commands after a controller timeout, rather than using stale data.
- Commands
  - Reject malformed mirror port tokens, invalid source suffixes, and extra arguments
    after `mirror status` or `mirror off` without changing the mirroring configuration.
  - Reject incomplete LAG group numbers and extra arguments after `lag show`,
    `lag <group> d` or `lag <group> lacp off` without changing configuration.
  - Reject extra arguments to `lacp off` and `lacp show`. A malformed
    `lacp off 1` no longer silently disables every LACP group.
  - Reject extra arguments to global `stp on`, `stp off`, `stp status` and
    `stp clear` before changing state. Rejecting an invalid per-port `edge`
    value now preserves the existing edge configuration.
  - Reject extra arguments to `bw status` and bandwidth changes before altering
    limits or flow-control mode.
  - Report invalid storm-control commands as errors instead of returning success
    after printing usage.
  - Reject unknown or extra cable-test arguments on copper ports before
    accessing the PHY or starting a link-interrupting diagnostic.
- IGMP
  - Validate received frame and IPv4 lengths, fragments, and every IGMPv3 record
    before accessing the ASIC. Truncated reports no longer use stale buffer
    bytes to change multicast membership.
  - Reject extra arguments to `igmp on`, `igmp off` and `igmp show` before
    changing state or accessing the ASIC.

- 10G RJ45 ports (RTL8261BE)
  - On the Hasivo S600WP-4GT-2XGT-SE the ports linked but received nothing. They now receive at 1G,
    2.5G, 5G and 10G.
  - New machine field `rtl8261_sds_inv` for the RTL8261BE SerDes lane polarity (MMD30 0xc1,
    `PHY_MMD30_SDS_GLOBAL_CFG`, flags `RTL8261_HSO_INV` and `RTL8261_HSI_INV`), set per board.
    The ZX310S boards keep `RTL8261_HSI_INV` (0xc1 = 0x0167), the S600W(P)-4GT-2XGT-SE needs
    `RTL8261_HSO_INV` (0x01a7) like its stock firmware.
  - Hasivo S600W(P)-4GT-2XGT-SE: front ports 5 and 6 were swapped in the web interface and CLI.

- Time
  - `rtl8372_init()` sets SDS 0 to SGMII as the stock firmware does. The masks were 0, so on RTL8372
    boards without 10G ports both SerDes stayed off, and with SDS 0 off `RTL837X_REG_SEC_COUNTER`
    does not hold a written value: NTP never retried after a failed first attempt at boot and
    froze the clock after a sync.
  - Uptime stayed 0 with an empty SFP slot on SDS 0: SDS 0 now stays in SGMII instead of off.

- Web UI
  - Keep an L2 entry visible when the switch rejects its deletion.
  - Firefox no longer fills a saved login into the new admin password fields. It also put the
    user name into the NTP poll interval, which marked the Time card as edited, so it kept its
    defaults (NTP off, no server, UTC-12:00) instead of the switch's settings.
  - Accept firmware uploads regardless of the file part's MIME type, including
    `application/macbinary` sent by Chrome on macOS for `.bin` files.
  - Store embedded assets uncompressed when gzip would not make them smaller, with the
    compression flag set separately for each file. Empty files no longer hide later assets.
  - Give the LLDP Name column the remaining table width and wrap long names.
  - Refuse MAC-table deletion when the requested index has aged out or is out of
    range, instead of using the next entry's data for a write.
  - Load MAC table entries as the table is scrolled, with a Load more button for
    keyboard access. Stop at an empty page or a repeated entry, not an assumed
    page count. Sorting and filtering apply to loaded entries only.
    Counts distinguish loaded entries from a completed table.

- Health
  - `HEALTH=1` builds no longer write past the phase timing arrays at the LLDP checkpoint, which
    corrupted the `link` slow counter and the DHCP client state. #658
- Networking
  - Wildcard UDP listeners reply to the current sender without retaining its
    address or transmitting stale replies during periodic polls.
  - The web server answers a request that arrives in the segment completing the
    TCP handshake, as it does when the client's ACK of the SYNACK is lost. It
    used to acknowledge the request and wait until the idle timeout reset the
    connection.
- SNMP
  - Valid requests exceeding the stored varbind limit return tooBig instead of timing out.
  - A transient hardware timeout no longer disables monitoring until reboot;
    reads resume once the SFR engine and statistics selector are idle.
  - Align SNMP status labels and values with the existing settings-row spacing,
    typography and theme colors.
- PHY
  - Setting a port's duplex on an autonegotiated link now changes only the duplex bits of the
    advertisement. It used to clear the rest of the register, selector field and pause included.
  - Report EEE activity on logical port 8 in both the web UI and `eee status`.
- Config
  - A startup configuration line longer than the command buffer no longer stops the replay:
    the offending line is skipped and the following lines are still applied.
  - The web UI and the configuration upload now refuse a line the replay cannot take,
    instead of writing it to flash.
- Web UI
  - The Statistics table and the Dashboard's Traffic table are only as wide as their content, and
    their counter headers line up with their right-aligned values instead of stretching across the page.

- Startup
  - Initialised and zero-initialised globals above xdata 0x4000 now get their values at boot.
    Hardware reset leaves SFR 0x97 at 1, which maps xdata 0x4000-0xbfff to the flash image,
    and it was cleared only in `main()`, after the C startup code had copied and cleared them.
    This showed as a random web session timeout and LLDP blocked on some ports without config.
- Serial console
  - Keys that send an escape sequence the line editor does not use (Home, End, PgUp, the function keys,
    Ctrl-arrows, ...) no longer hang the switch. The sequence is now ignored. #664

- LLDP
  - An LLDPDU with a malformed Port ID (no identifier octets, a reserved subtype, a MAC address
    that is not six octets) or a truncated TLV is ignored instead of publishing a neighbour with
    an empty Port ID or the default TTL.
  - Each port has its own transmit timer, as 802.1AB has it: a port that comes up, or
    `lldp on`, sends one LLDPDU at once and then one per interval. The four fast LLDPDUs
    go out only on a port that learned a new neighbour, not on every port.

- Storm control
  - A limit that gets no meter is an error now. It was reported as applied and saved.

- ACL
  - Saving ACL changes preserves parent/`and` replay order, removes deleted
    chains, and retains field-selector disable commands.
  - Explicit ACL meter reservations replay before dynamic storm-control allocation.
  - Ports after interrupt, GPIO and S-VLAN actions remain ingress restrictions
    instead of becoming unintended redirects.
  - ACL meter configuration and policing use the shared meter allocator, refusing
    storm-control collisions without changing existing rules or leaking reservations.
  - Place the shared meter allocator in BANK2 to avoid overflowing BANK3 when
    packaging firmware with the CI compiler.

- 10G RJ45 ports (RTL8261BE)
  - `port <n> auto` now advertises 5G and 10G on these ports, it left a 10G partner at 2.5G. The
    forced 5G and 10G settings advertise their speed instead of 2.5G.

## Breaking changes

- HTTP API
  - The JSON API is reshaped, see [doc/api.md](doc/api.md). `/status.json` is split into
    `/ports.json` and `/traffic.json`, `/mtu.json` and `/lacp.json` are folded into
    `/ports.json` and `/lag.json`, and `/vlanlist` is now `/vlanlist.json`.
  - Every port number is the number on the front panel, with 0 for the CPU port. Port
    masks are lists of port numbers, on/off values are booleans, and
    `/information.json` no longer carries `logPort`.
  - Scripts that read the old endpoints must be updated; there are no compatibility routes.

- Frame sizes
  - RTL837x ports start with an RX maximum frame length of 1522 bytes, set before
    the saved configuration is replayed. Larger-frame setups that relied on the
    inherited startup limit must save explicit `mtu <port> <size>` commands.

- Updates
  - The MokerLink ZX-SWTGW218AS reports `MACHINE_MODEL` `MokerLink ZX-SWTGW218AS` instead of
    `SWTGW218AS 8+1 Managed Switch`. `tools/fwupdate.py` refuses an image without the model
    name the switch reports, so updating a switch that runs an older build needs `--force` once.

- Config
  - VLAN don't accept port `u`-suffix anymore.
    So `vlan 1 4u` is not valid anymore.
    Replace it with `vlan 1 4`.
- Commands
  - port zero/`0` is treated as the `CPU_PORT`. #326
  - Many commands don't accept the CPU_PORT anymore. See #334.
    When the CPU_PORT is needed, the command/service will add the CPU_PORT automaticly.
    Only `isolate` accept the CPU_PORT as destination port.
- HTTP
  - Scripts reading `/eee.json` or `logPort` from `/status.json` need `eee` from `/status.json`
    and the `logPort` array of `/information.json` instead.

## [v0.1_aplha] - 2025-11-03

First release.