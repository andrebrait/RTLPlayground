# Prometheus exporter

Build with `make MACHINE=<profile> PROMETHEUS=1`. Without the flag the
firmware has no exporter code; the Web UI's Prometheus controls stay hidden. It
can be combined with `SNMP=1`; both use the same bounded hardware readers in
`snmp_hw.c`.

The exporter serves `GET /metrics` on its own TCP port, 9100, in the
Prometheus text format (version 0.0.4). It has its own connection, so a scrape
and the web interface can run at the same time. The web server on port 80 does
not serve `/metrics`. The same port serves the MAC table at
[`GET /fdb`](#mac-table) and the hardware counters in binary at
[`GET /mib`](#counter-dump). Metric names, types and labels follow
`prometheus-node-exporter-lua` on OpenWrt `realtek` switches, so dashboards and
alerting rules written for those switches also apply here.

## Turning it on

The exporter starts disabled. Turn on **Prometheus exporter** in **System → Services**,
or use the console or UART:

```
prometheus on
prometheus show
prometheus off
```

The change applies immediately. **Save to flash** keeps it after a reboot.
While the exporter is off, the switch resets connections to port 9100 once the
handshake completes; a request that arrives after `prometheus off` on an open
connection gets 404. The first TCP segment of the request must start with
`GET /metrics` followed by a space, or by a query and then a space, or with
`GET /fdb` or `GET /mib` followed by a space or a query, which is ignored; anything
else returns 404, including other methods such as `HEAD`. The MIB
families are added when the query has a `mib=1` parameter; other query
parameters are ignored.

`/metrics`, `/fdb` and `/mib` need no login: Prometheus cannot hold a web session.
Anyone who can reach port 9100 can read the counters, port names, SFP
module details, hostname and, through `/fdb`, the MAC address, VLAN and port of
every device the switch has learned while the exporter is on. Restrict
management access accordingly.

## Scrape configuration

```yaml
scrape_configs:
  - job_name: rtlplayground
    static_configs:
      - targets: ["192.0.2.10:9100"]
  # Optional: the full ASIC MIB counter set, at a slower interval.
  - job_name: rtlplayground-mib
    scrape_interval: 5m
    params:
      mib: ["1"]
    static_configs:
      - targets: ["192.0.2.10:9100"]
```

## Metrics

Each port is labelled `device="lan<N>"`, where N is the front-panel port
number. The configured port name is reported only as `ifalias` in
`node_network_info`, so renaming a port does not start new series.

| Family | Notes |
|---|---|
| `node_uname_info` | `sysname="RTLPlayground"`, firmware version and build date, board name, hostname |
| `node_boot_time_seconds`, `node_time_seconds` | Only while NTP is synchronised |
| `node_hwmon_chip_names`, `node_hwmon_temp_celsius` | SoC sensor as `chip="thermal_thermal_zone0"`; SFP modules as `chip="sfp_lan<N>"` |
| `node_thermal_zone_temp` | SoC temperature, `type="cpu-thermal"`, `zone="0"` |
| `node_network_info` | `operstate` is `up`, `down` (PHY powered down) or `lowerlayerdown`; `address`, `ifalias` |
| `node_network_carrier` | 1 with link |
| `node_network_speed_bytes` | Omitted while the link is down |
| `node_network_receive_bytes_total`, `node_network_transmit_bytes_total` | Include the FCS |
| `node_network_receive_packets_total`, `node_network_transmit_packets_total` | Unicast + multicast + broadcast |
| `node_network_receive_multicast_total` | |
| `node_network_receive_errs_total`, `node_network_receive_frame_total` | RX CRC/alignment errors |
| `node_network_receive_drop_total` | Drop events |
| `node_network_transmit_drop_total` | Out discards |
| `node_network_transmit_errs_total`, `node_network_transmit_carrier_total` | Excessive plus late collisions |
| `node_network_transmit_colls_total` | Collisions |
| `rtlplayground_fdb_learned_entries` | MAC addresses currently learned on the port. RTL837x only |
| `rtlplayground_sfp_info` | `vendor`, `model`, `serial` of an inserted module |
| `rtlplayground_sfp_los` | Loss of signal, on boards with a LOS pin |
| `rtlplayground_sfp_voltage_volts`, `rtlplayground_sfp_tx_bias_amperes`, `rtlplayground_sfp_tx_power_watts`, `rtlplayground_sfp_rx_power_watts` | Digital diagnostics |
| `rtlplayground_sfp_external_calibration` | 1 for a module whose diagnostics are externally calibrated |

The error and drop mapping is the one the OpenWrt realtek DSA driver uses
(`otto_stats_update_link()`). Unlike that driver, byte counters include the
4-byte FCS and transmitted packets are not reduced by discards.

With a `mib=1` query parameter the scrape also contains every named ASIC MIB
counter as an `untyped` `node_ethtool_*` family, the counterpart of OpenWrt's ethtool
collector. Counters that exist in the OpenWrt RTL930x driver keep its names,
for example `node_ethtool_transmitted_crcalignerrors`; the others take their
Web UI name, for example `node_ethtool_received_ether_crc_align_errors`. On an
RTL836x only the counters with the same meaning as an RTL837x one are included:
24 of its 58, numbers 0 to 10 and 28 to 40 in [`/counters.json`](api.md#counters).

## MAC table

`GET /fdb` returns the unicast MAC table as `text/plain`, one line for each
entry, sent while it is read:

```
001122334455 1 3 d
66778899aabb 20 0 s
end 2
```

| Field | Meaning |
|---|---|
| 1 | MAC address, 12 lower-case hexadecimal digits |
| 2 | VLAN ID, decimal |
| 3 | Front-panel port number as in `device="lan<N>"`, or 0 for the switch itself |
| 4 | `d` for a learned (dynamic) entry, `s` for a static one |

The last line is `end` and the number of entries before it. An answer without
that line is not complete, because the connection broke or the table stopped
answering: discard it and ask again. The entries are read while they are sent,
so an address that moves or ages out meanwhile can be missing or appear twice.
Firmware without `/fdb` answers 404, as does an exporter that is turned off
while a connection is open.

On RTL837x, `rtlplayground_fdb_learned_entries` tells a client when to read the
table again: a changed count means a changed table. The count stays the same
when one address replaces another on the same port, and the switch reports no
such changes, so also read the table at a slower fixed
interval.

## Counter dump

`GET /mib` returns the hardware MIB counters of every port as
`application/octet-stream`, for a client that wants them often: the answer
is much smaller than `/metrics?mib=1`, 4 KB instead of 60 KB on a 9-port RTL837x
switch, and the switch formats no text. It starts with 8 bytes:

| Offset | Meaning |
|---|---|
| 0 | `RMIB` in ASCII |
| 4 | Format version, 1. Reject any other |
| 5 | Counter set: 1 for the RTL837x, 2 for the RTL836x. Reject any other |
| 6 | Number of ports, *P* |
| 7 | Counters for each port, *C*: 52 in set 1, 58 in set 2 |

*P* records follow. Each is one byte, the front-panel port number as in
`device="lan<N>"`, and *C* counters of 8 bytes, most significant byte first.
The order of the counters is the one of [`/counters.json`](api.md#counters),
without the unlabeled entries after 51 that it has on an RTL837x. In
set 1 most hold two 32-bit counters, the upper and the lower four bytes, as that
table says. In set 2 every value is one counter.

A complete answer is exactly 8 + *P* x (1 + 8 x *C*) bytes long: 3,761 for a
9-port RTL837x switch. A shorter one is not complete, because the connection broke or a
counter could not be read: discard it and ask again. Firmware without `/mib`
answers 404.

If the answer stays short, one counter cannot be read. The others are still
available:

- On an RTL837x, `/metrics?mib=1` leaves out only the families that need that
  counter.
- On an RTL836x, `/metrics?mib=1` has only counters 0 to 10 and 28 to 40.
  `/counters.json?port=<N>` on the web server, which needs a login, has all 58 of a
  port, with `null` for one that cannot be read.

## Limits

- A hardware read that does not complete in its bounded time leaves that one
  sample out of the scrape, and ends a counter dump early. No value is invented.
- Digital diagnostics are reported only for internally calibrated modules.
  Externally calibrated modules report `rtlplayground_sfp_external_calibration 1`
  and no diagnostic values.
- `node_network_info` has no `duplex` label.
- The response is generated while it is sent, one buffer (one MSS) at a time,
  so a scrape is not a single snapshot.
- One request, `/metrics`, `/fdb` or `/mib`, is served at a time. A second connection's SYN is dropped until the
  first connection is closed, and its client retries.
