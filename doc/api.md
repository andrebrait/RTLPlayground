## HTTP API

The switch firmware implements a JSON API which underpins the webUI.
Port numbers referred to throughout the API are physical port numbers
and should reflect the physical numbers visible on the switch.

The following endpoints are supported:
 * /bandwidth.json
 * /counters.json?port=<PORTNUM>
 * /defaults.json
 * /information.json
 * /isolation.json
 * /l2.json
 * /lag.json
 * /lldp.json
 * /mirror.json
 * /ports.json
 * /stp.json
 * /stpcnt.json
 * /storm.json
 * /traffic.json
 * /vlan.json?vid=<VLANID>
 * /vlanlist.json

A build with `SNMP=1` also serves `/snmp_config`, the SNMP part of the
configuration as text (see [SNMP](snmp.md)). A build with `PROMETHEUS=1` serves
[`/metrics`, the whole unicast MAC table, `/fdb`, and the counters of every port in
binary, `/mib`](prometheus.md), on its own port, 9100.

On an RTL836x switch a counter the chip cannot read is `null`, in `/traffic.json`
and in `/counters.json`, and `/counters.json` lists that family's own counters.



## bandwidth
```json
[
    {"port":1,"iLimited":false,"iBW":"0x0fffff","iAction":"drop","eLimited":false,"eBW":"0x0fffff"},
    {"port":2,"iLimited":false,"iBW":"0x0fffff","iAction":"fc","eLimited":false,"eBW":"0x0fffff"},
    ...
]
```
Array of port properties


| Property | Description
|----------|------------
| `port` | The physical port number
| `iLimited` | Apply ingress (inbound) limit
| `iBW` | The ingress rate limit applied
| `iAction` | Action to preform on limit exceedence, "drop" - drop frame "fc" - use TCP flow control
| `eLimited` | Apply egress (outbound) limit
| `eBW` | The egress rate limit applied

## counters
GET parameter `port=<PORTNUM>`
Array of counters for the specified port
```json
    ["0x22cc9","0x51b02","0x2d4","0x1f","0x164","0x262","0x17b","0x0","0x6","0x0","0x0","0x0","0x0","0x0","0x17b","0x0","0x0","0x0","0x0","0x0","0x2b1","0x1f40000002a","0x7800000008","0x1620000004e","0x8400000008","0x5000000a4","0x0","0x0","0x0","0x3dd","0x45700000000","0x3dd","0x45700000000","0x0","0x0","0x0","0x0","0x0","0x0","0x0","0x0","0x0","0x0","0x0","0x0","0x3dd","0x3dd","0x457","0x0","0x0","0x0","0x0","0x0","0x0","0x0"]
```
| Index | Description
| ----|--------------------
| 0 | Interface-in Octets (64-bit)
| 1 | Interface-out Octets (64-bit)
| 2 | Interface-in Unicast Pkts (64-bit)
| 3 | Interface-in Multicast Pkts (64-bit)
| 4 | Interface-in Broadcast Pkts (64-bit)
| 5 | Interface-out Unicast Pkts (64-bit)
| 6 | Interface-out Multicast Pkts (64-bit)
| 7 | Interface-out Broadcast Pkts (64-bit)
| 8 | Upper 32-bits: Interface out discards; lower 32-bits: 802.1d Tp Port in discards
| 9 | Upper 32-bits: 802.3 Single collision frames; lower 32-bits: 802.3 Multi collision frames
| 10 | Upper 32-bits: 802.3 Deferred transmissions; lower 32-bits: 802.3 Late collisions
| 11 | Upper 32-bits: 802.3 Excessive collisions; lower 32-bits: 802.3 Symbol errors
| 12 | Upper 32-bits: 802.3 Control in unknown opcodes; lower 32-bits: 802.3 In Pause frames
| 13 | Upper 32-bits: 802.3 Out Pause frames; lower 32-bits: Ether drop events
| 14 | Upper 32-bits: TX Ether Broadcast Pkts; lower 32-bits: TX Ether Multicast Pkts
| 15 | Upper 32-bits: TX Ether CRC Align errors; lower 32-bits: RX Ether CRC Align errors
| 16 | Upper 32-bits: TX Ether Undersized Pkts; lower 32-bits: RX Ether Undersized Pkts
| 17 | Upper 32-bits: TX Ether Oversized Pkts; lower 32-bits: RX Ether Oversized Pkts
| 18 | Upper 32-bits: TX Ether Fragments; lower 32-bits: RX Ether fragments
| 19 | Upper 32-bits: TX Ether Jabbers; lower 32-bits: RX Ether Jabbers
| 20 | Upper 32-bits: TX Ether Collisions; lower 32-bits: TX Ether Pkts 64 Octets
| 21 | Upper 32-bits: RX Ether Pkts 64 Octets; lower 32-bits: TX Ether 65-127 Octets
| 22 | Upper 32-bits: RX Ether 65-127 Octets; lower 32-bits: TX Ether Pkts 128-255 Octets
| 23 | Upper 32-bits: RX Ether Pkts 128-255 Octets; lower 32-bits: TX Ether Pkts 256-511 Octets
| 24 | Upper 32-bits: RX Ether Pkts 256-511 Octets; lower 32-bits: TX Ether Pkts 512-1023 Octets
| 25 | Upper 32-bits: RX Ether Pkts 512-1023 Octets; lower 32-bits: TX Ether Pkts 1024-1518 Octets
| 26 | Upper 32-bits: RX Ether Pkts 1024-1518 Octets; lower 32-bits: unlabeled counter
| 27 | Upper 32-bits: RX Ether Undersized Drop Pkts; lower 32-bits: TX Ether Pkts >1518 Octets
| 28 | Upper 32-bits: RX Ether Pkts >1518 Octets; lower 32-bits: TX Ether Pkts too large
| 29 | Upper 32-bits: RX Ether Pkts too large; lower 32-bits: TX Ether Flexible Octets Set 1
| 30 | Upper 32-bits: RX Ether Flexible Octets Set 1; lower 32-bits: TX Ether Flexible Octets CRC Set 1
| 31 | Upper 32-bits: RX Ether Flexible Octets CRC Set 1; lower 32-bits: TX Ether Flexible Octets Set 0
| 32 | Upper 32-bits: RX Ether Flexible Octets Set 0; lower 32-bits: TX Ether Flexible Octets CRC Set 0
| 33 | Upper 32-bits: RX Ether Flexible Octets CRC Set 0; lower 32-bits: Length Field Errors
| 34 | Upper 32-bits: False Carriers; lower 32-bits: Undersized Octets
| 35 | Upper 32-bits: Framing Errors; lower 32-bits: unlabeled counter
| 36 | Upper 32-bits: RX MAC Discards; lower 32-bits: RX MAC IPG Short Drop
| 37 | Upper 32-bits: unlabeled counter; lower 32-bits: 802.1d TP Learned Entry Discards
| 38 | Upper 32-bits: Egress Queue 7 Dropped Pkts; lower 32-bits: Egress Queue 6 Dropped Pkts
| 39 | Upper 32-bits: Egress Queue 5 Dropped Pkts; lower 32-bits: Egress Queue 4 Dropped Pkts
| 40 | Upper 32-bits: Egress Queue 3 Dropped Pkts; lower 32-bits: Egress Queue 2 Dropped Pkts
| 41 | Upper 32-bits: Egress Queue 1 Dropped Pkts; lower 32-bits: Egress Queue 0 Dropped Pkts
| 42 | Upper 32-bits: Egress Queue 7 Out Pkts; lower 32-bits: Egress Queue 6 Out Pkts
| 43 | Upper 32-bits: Egress Queue 5 Out Pkts; lower 32-bits: Egress Queue 4 Out Pkts
| 44 | Upper 32-bits: Egress Queue 3 Out Pkts; lower 32-bits: Egress Queue 2 Out Pkts
| 45 | Upper 32-bits: Egress Queue 1 Out Pkts; lower 32-bits: Egress Queue 0 Out Pkts
| 46 | TX Good Counter (64-bit)
| 47 | RX Good Counter (64-bit)
| 48 | Upper 32-bits: RX Error Counter; lower 32-bits: TX Error Counter
| 49 | TX Good Counter PHY (64-bit)
| 50 | RX Good Counter PHY (64-bit)
| 51 | Upper 32-bits: RX Error Counter PHY; lower 32-bits: TX Error Counter PHY
| 52 to 54 | Unlabeled counters

An RTL836x switch lists its own counters, one for each index:

| Index | Description
| ----|--------------------
| 0 | Interface in Octets (64-bit)
| 1 | 802.3 FCS errors
| 2 | 802.3 Symbol errors
| 3 | 802.3 In Pause frames
| 4 | 802.3 Control in unknown opcodes
| 5 | Ether fragments
| 6 | Ether jabbers
| 7 | Interface in Unicast Pkts
| 8 | Ether drop events
| 9 | Interface in Multicast Pkts
| 10 | Interface in Broadcast Pkts
| 11 | In MLD checksum errors
| 12 | In IGMP checksum errors
| 13 | In MLD specific query
| 14 | In MLD general query
| 15 | In IGMP specific query
| 16 | In IGMP general query
| 17 | In MLD leaves
| 18 | In IGMP leaves
| 19 | Ether RX/TX Octets (64-bit)
| 20 | Ether RX/TX undersize Pkts
| 21 | Ether RX/TX oversize Pkts
| 22 | Ether RX/TX Pkts 64 Octets
| 23 | Ether RX/TX Pkts 65-127 Octets
| 24 | Ether RX/TX Pkts 128-255 Octets
| 25 | Ether RX/TX Pkts 256-511 Octets
| 26 | Ether RX/TX Pkts 512-1023 Octets
| 27 | Ether RX/TX Pkts 1024-1518 Octets
| 28 | Interface out Octets (64-bit)
| 29 | 802.3 Single collision frames
| 30 | 802.3 Multi collision frames
| 31 | 802.3 Deferred transmissions
| 32 | 802.3 Late collisions
| 33 | Ether collisions
| 34 | 802.3 Excessive collisions
| 35 | 802.3 Out Pause frames
| 36 | Interface out discards
| 37 | 802.1d Tp Port in discards
| 38 | Interface out Unicast Pkts
| 39 | Interface out Multicast Pkts
| 40 | Interface out Broadcast Pkts
| 41 | Out OAMPDU Pkts
| 42 | In OAMPDU Pkts
| 43 | In IGMP joins success
| 44 | In IGMP joins fail
| 45 | In MLD joins success
| 46 | In MLD joins fail
| 47 | In report suppression drops
| 48 | In leave suppression drops
| 49 | Out IGMP reports
| 50 | Out IGMP leaves
| 51 | Out IGMP general query
| 52 | Out IGMP specific query
| 53 | Out MLD reports
| 54 | Out MLD leaves
| 55 | Out MLD general query
| 56 | Out MLD specific query
| 57 | In known multicast Pkts

## defaults
```json
{
    "lldp":false,
    "ports":[
        {"port":1,"lldp":true,"en":true,"eee":true},
        ...
        {"port":9,"lldp":true}
    ]
}
```
The settings this board starts with before the saved configuration is replayed.
The web interface leaves a setting that matches them out of the saved configuration.

| Property | Description
|----------|------------
| `lldp` | LLDP on or off
| `ports` | Array of port defaults

### Port defaults

| Property | Description
|----------|------------
| `port` | The physical port number
| `lldp` | The port sends LLDPDUs
| `en` | The port is enabled (copper ports only)
| `eee` | EEE is advertised (copper ports only, and only on boards whose ports all have the same speeds)

## information
```json
{
    "ip_address":"192.168.10.247",
    "ip_gateway":"192.168.10.1",
    "ip_netmask":"255.255.255.0",
    "syslog_server":"0.0.0.0:514",
    "session_timeout":3600,
    "ip_source":"static",
    "mac_address":"01:02:03:04:05:06",
    "hostname":"RTLPlayground-124737",
    "sw_ver":"v0.1.0-af3957e",
    "build_date":"2026-11-05 13:29:46",
    "hw_ver":"Hi-Source HI-k0801WS",
    "pcb_ver": "PCB_K0801W_V2_0",
    "chip_temp":"47.3 C",
    "flash_size":"2 MB",
    "sfp_slot_0":"SOD-10GT-I"
}
```
| Property | Description
|----------|------------
| `ip_address` | Management IP of the switch
| `ip_gateway` | Management IP default gateway
| `ip_netmask` | Management IP netmask
| `syslog_server` | IP and port of syslog server if configured, (`0.0.0.0:514` by default)
| `session_timeout` | In seconds before the HTTP session times out
| `ip_source` | `static` or `dhcp`
| `mac_address` | MAC address of the CPU-port of the switch
| `hostname` | Configured hostname
| `sw_ver` | Firmware build version
| `build_date` | Firmware build date
| `hw_ver` | Hardware description
| `pcb_ver` | The PCB configuration used to build the firmware
| `chip_temp` | Temperature of the chipset
| `flash_size` | Size of the firmware flash
| `sfp_slot_0` | Descriptor of the module in the first SFP slot

With features that are compiled in or depend on the board, more properties follow:

| Property | Description
|----------|------------
| `uptime` | Seconds since boot, as a hexadecimal number
| `sfp_slot_1` | Descriptor of the module in the second SFP slot
| `snmp` | With `SNMP=1`: the status bytes of the SNMP agent, without its communities
| `prometheus` | With `PROMETHEUS=1`: whether the `/metrics` exporter is on
| `mib_family` | `rtl836x` on an RTL836x switch: `/counters.json` then lists that family's counters
| `poe_ports` | The number of ports with switchable PoE, counted from port 1


## isolation
```json
[
    {"port":1,"allow":[1,2,3,4,5,6,7,8,9,0]},
    {"port":2,"allow":[1,2,3,4,5,6,7,8,9,0]},
    ...
]
```
Array of ports

| Property | Description
|----------|------------
| `port` | The physical port number
| `allow` | The list of physical ports this port is permitted to send to, 0 is the CPU

## l2
```json
[
    {"vlan":"002","mac":"01:02:03:04:05:99","type":"l","port":6,"lag":2,"idx":"0100"},
    {"vlan":"001","mac":"01:02:03:04:05:ef","type":"l","port":6,"lag":2,"idx":"0630"},
    {"vlan":"002","mac":"01:02:03:04:05:ef","type":"l","port":6,"lag":2,"idx":"0a30"},
    {"vlan":"001","mac":"01:02:03:04:05:37","type":"s","port":0,"lag":0,"idx":"0a74"},
    {"vlan":"002","mac":"01:02:03:04:0b:99","type":"l","port":6,"lag":2,"idx":"0100"},
    ...
]
```
List of MAC addresses, at most 30 for each request: `/l2.json?idx=<N>` continues
from table index N. An RTL836x switch replies `null` while its table is busy.

`/l2_del.json?idx=<N>` deletes the entry at table index N and replies
`{"result":1}`, or `{"result":0}` when that entry is gone, is not at that index
any more or is the switch's own address.

| Property | Description
|----------|------------
| `vlan` | The VLAN ID the mac applies to
| `mac` | The mac address
| `type` | `l` or `s` for `learned` or `static`
| `port` | The physical port the mac applies to
| `lag` | The LAG number it applies to (0 if none)
| `idx` | Internal mac address table index

## lag
```json
{
    "lags":[
        {"lagNum":0,"type":"static","members":[],"hash":"0000003f"},
        {"lagNum":1,"type":"lacp","members":[6,7],"active_members":[6],"valid":true,"aggregator":"ce11a001a010","hash":"0000007e"},
        ...
    ],
    "ports":[
        {"p":1,"lag":255,"a":"00","pt":"00","rs":0,"rx":"0000","psys":"000000000000"},
        ...
        {"p":6,"lag":1,"a":"3f","pt":"3f","rs":4,"rx":"0053","psys":"ce11a001a010"},
        {"p":7,"lag":1,"a":"07","pt":"40","rs":0,"rx":"0000","psys":"000000000000"},
        ...
    ]
}
```
Object representing static and LACP lags

| Property | Description
|----------|------------
| `lags` | Array of LAG objects
| `ports` | Array of current port status objects


### LAG objects

| Property | Description
|----------|------------
| `lagNum` | The identifier of the LAG, from 0: an RTL837x has four groups, an RTL836x two
| `type` | `static` or `lacp`
| `members` | The physical port numbers that are configured to be in the LAG
| `active_members` | For LACP LAGs, the members that currently participating
| `valid` | Whether the LACP LAG is currently valid
| `aggregator` | MAC Address of the aggregating device
| `range` | On an RTL836x only: the physical ports this group can take
| `hash` | Load balancing methods to use

### Current port status objects

| Property | Description
|----------|------------
| `p` | Physical port number
| `lag` | Number of the LAG the port is participating in
| `a` | Actor
| `pt` | Partner
| `rs` | RX State
| `rx` | Number of received LACPDUs
| `psys` | Remote system mac address

## lldp
```json
{
    "on":true,
    "tlv":127,
    "portStatus":[
        {"port":1,"name":"","permitted":true},
        ...
    ],
    "neighbors":[
        {"port":3,"chassis":"02:11:22:33:44:55","portId":"gi1","sysName":"core","sysDesc":"","portDesc":"uplink","mgmtAddr":"192.0.2.1","caps":4,"pvid":1,"mtu":1522,"agg":0,"mau":30,"aneg":2,"warn":0,"poe":null,"poeClass":null,"poeReq":null,"ttl":118}
    ]
}
```
| Property | Description
|----------|------------
| `on` | Global LLDP on/off, in off the switch will forward LLDPDU's (like a "dumb switch")
| `tlv` | The optional TLVs the switch sends, one bit each in the order of `lldp tlv`: portdesc, syscap, mgmt, pvid, macphy, lag, mfs
| `portStatus` | Array of LLDP Port Configurations
| `neighbors` | Array of the neighbours the switch has heard

### LLDP Port Configurations

| Property | Description
|----------|------------
| `port` | Physical port number
| `name` | The name of the port
| `permitted` | if true, the switch transmits LLDPBUs on this port, if false it does not

### LLDP neighbours

| Property | Description
|----------|------------
| `port` | Physical port number the neighbour was heard on
| `chassis`, `portId`, `sysName`, `sysDesc`, `portDesc`, `mgmtAddr` | What the neighbour announces about itself
| `caps` | Its enabled system capabilities, as the bits of the TLV
| `pvid`, `mtu` | Its port VLAN ID and maximum frame size, 0 when not announced
| `agg` | Link aggregation: 0 not announced, 1 capable, 2 in a group
| `mau`, `aneg` | Its MAU type, and auto-negotiation: 0 not announced, 1 supported, 2 enabled
| `warn` | Mismatches with this switch: bit 0 frame size, bit 1 aggregation, bit 2 a chassis ID seen on two ports
| `poe`, `poeClass`, `poeReq` | PoE standard (`af` or `at`), class and requested power in 0.1 W of a powered device, `null` when not announced
| `ttl` | Seconds until the entry expires


## mirror
```json
{
    "enabled":false,
    "mirrorPort":1,
    "mirror_rx":[],
    "mirror_tx":[]
}
```
| Property | Description
|----------|------------
| `enabled` | Whether port mirroring is enabled or not
| `mirrorPort` | The port that will receive the mirrored data
| `mirror_rx` | List of physical port numbers that the mirror will receive a copy of received packets for
| `mirror_tx` | List of physical port numbers that the mirror will receive a copy of transmitted packets for


## ports
```json
[
    {"port":1,"name":"","isSFP":false,"enabled":true,"adv":["2.5G","1G","100M-FD","100M-HD","10M-FD","10M-HD"],"mtu":"0x3fff","fc":21,"eee":1127,"poe_admin":true,"poe_on":null},
    {"port":2,"name":"","isSFP":false,"enabled":true,"adv":["2.5G","1G","100M-FD","100M-HD","10M-FD","10M-HD"],"mtu":"0x3fff","fc":1,"eee":7},
    ...
    {"port":9,"name":"","isSFP":true,"enabled":true,"sfp_options":"0x68","sfp_temp":"0x2640","sfp_vcc":"0x83bd","sfp_txbias":"0x0bb8","sfp_txpower":"0x1390","sfp_rxpower":"0x09c0","sfp_state":"0x02","sfp_vendor":"OEM","sfp_model":"SOD-10GT-I","sfp_serial":"A1A1A1A1A1A1","sfp_los":true,"mtu":"0x3fff","fc":48}
]
```
| Property | Description
|----------|------------
| `port` | Physical port number
| `name` | User entered name
| `isSFP` | Is SFP port
| `enabled` | Is port enabled/disabled in the firmware
| `adv` | List of advertised link modes
| `mtu` | Maximum Transmission Unit
| `fc` | Flow control (802.3x pause), one bit each: 0 pause and 1 asymmetric pause advertised, 2 and 3 the same offered by the link partner, 4 TX and 5 RX pause negotiated
| `eee` | Energy Efficient Ethernet, copper ports only: bits 0-4 advertised at 100M, 1G, 2.5G, 5G and 10G, bits 5-9 the same advertised by the link partner, bit 10 EEE in use
| `poe_admin` | Ports with switchable PoE only: whether the port may deliver power
| `poe_on` | Whether the port delivers power; `null` while the firmware cannot tell

`fc` is not the `iAction` of `/bandwidth.json`: that one says what an exceeded
ingress rate limit does.

## stp
```json
{
    "on":true,"type":"rstp","prio":8,"hello":2,"maxage":20,"fwd":15,"txhold":6,"pcs":"long","bh":"flood","tcs":"0x000002a8","rMaxage":20,"rFwd":15,"rootPrio":"8000","rootMac":"010203040506","myMac":"010203040506","cost":"0x00000000","weRoot":true,"tc":"0x0000",
    "ports":[
        {"p":1,"st":3,"role":2,"f":69,"pc":"0x00000000","prio":128,"p2":0,"lk":1,"lg":0,"db":"8000010203040506","dp":"8001","dc":"0x00000000"},
        {"p":2,"st":3,"role":0,"f":69,"pc":"0x00000000","prio":128,"p2":0,"lk":0,"lg":0,"db":"8000010203040506","dp":"8002","dc":"0x00000000"},
        ...
        {"p":102,"st":3,"role":2,"f":69,"pc":"0x00000000","mbr":[6],"prio":128,"p2":0,"lk":1,"lg":0,"db":"8000010203040506","dp":"8066","dc":"0x00000000"}
    ]
}
```
| Property | Description
|----------|------------
| `on` | Enabled/Disabled globally
| `type` | "rstp" (rapid) or "stp" (legacy)
| `prio` | Bridge Priority
| `hello` | Hello time (s)
| `maxage` | Max Age (s)
| `fwd` | This device's configured foward delay (s)
| `txhold` | Transmit Hold
| `pcs` | Path cost ("short" or "long")
| `bh` | BPDU behaviour while disabled, "flood" or "filter"
| `tcs` | Seconds since last topology change
| `rMaxage` | Root bridge max age (s)
| `rFwd` |  Root bridge forward delay (s)
| `rootPrio` | Root bridge priority
| `rootMac` | Root bridge MAC address
| `myMac` | This device MAC address
| `cost` | Cost to reach the root bridge
| `weRoot` | true if we are the root bridge
| `tc` | Number of topology changes
| `ports` | Array of STP Port Status

### STP Port Status
| Property | Description
|----------|------------
| `p` | Physical port number, if > 100 it is LAG number + 100
| `st` | Port state 
| `role` | STP port role
| `f` | Port flags (such as edge, root, BPDUGuard etc)
| `pc` | Path cost
| `mbr` | List of port members (for LAGs)
| `prio` | Port Priority
| `p2` | Point-to-point 
| `lk` | Previous link state that STP saw
| `lg` | Link partner is using legacy STP (not RSTP/MSTP etc)
| `db` | Designated bridge
| `dp` | Designated port
| `dc` | Designated cost

## stpcnt
```json
{
    "on":true,
    "hz":50,
    "tc":"0002",
    "ports":[
        {"p":1,"c":"0000000000009220000000000000000029fc"},
        {"p":2,"c":"00000000000000000000000000000000ffff"},
        {"p":3,"c":"000091790000000300000002000000030005"},
        {"p":4,"c":"000091770000000300000002000000000005"}
        ...
    ]
}
```
| Property | Description
|----------|------------
| `on` | STP enabled
| `hz` | STP timer frequency
| `tc` | Number of topology changes
| `ports` | Array of STP port counters


### STP Port Counters
| Property | Description
|----------|------------
| `p` | Physical port number
| `c` | Hex string of 4x32 bit counters (Number of BPDU RX, Number of BPDU RX, No of TC BPDU's received, No of TC BPDU's sent), then 16 bits with the age of the last BPDU

## traffic
```json
[
    {"port":1,"link":"1000M","txG":"0x6ce","txB":"0x0","rxG":"0x7f6","rxB":"0x0","macs":"0x1"},
    {"port":2,"link":"DOWN","txG":"0x0","txB":"0x0","rxG":"0x0","rxB":"0x0","macs":"0x0"},
    ...
]
```
| Property | Description
|----------|------------
| `port` | Physical port number
| `link` | Current link mode
| `txG` | Number of transmitted good frames
| `txB` | Number of transmitted bad frames
| `rxG` | Number of received good frames
| `rxB` | Number of received bad frames
| `macs` | Number of MAC addresses learned from this port

## vlan
```json
{
    "untagged_members":[1,2,3,4,5,8,9],
    "tagged_members":[],
    "name":"",
    "pvid":[1,2,3,4,5,8,9]
}
```
| Property | Description
|----------|------------
| `untagged_members` | Ports that will send participate in this VLAN by transmitting untagged frames
| `tagged_members` | Ports that will send participate in this VLAN by transmitting and receiving tagged frames
| `name` | The name of the VLAN
| `pvid` | List of physical ports that have their Port VLAN ID set to this VLAN

## storm
```json
[
    {
        "port":1,
        "bcast":{"enabled":true,"unit":"kbit/s","rate":"0x000037"},
        "mcast":{"enabled":false,"unit":"pps","rate":"0x000000"},
        "ucast":{"enabled":false,"unit":"pps","rate":"0x000000"},
        "umcast":{"enabled":false,"unit":"pps","rate":"0x000000"}
    }
]
```
Array of port settings
| Property | Description
|----------|------------
| `port` | Physical port number
| `bcast` | Broadcast traffic settings
| `mcast` | Multicast traffic settings
| `ucast` | Unknown unicast traffic settings
| `umcast` | Unknown multicast traffic settings

* Setting
| Property | Description
|----------|------------
| `enabled` | Storm control on or off
| `unit` | The unit of the rate "pps" or "kbit/s"
| `rate` | The value of the limit

## vlanlist
```json
{
    "mgmt":1,"vlan":[
        {"id":1,"name":""},
        {"id":2,"name":"vlanTwo"},
        ...
    ]
}
```
| Property | Description
|----------|------------
| `mgmt` | The management VLAN ID
| `vlan` | Array of VLAN objects

### VLAN Objects

| Property | Description
|----------|------------
| `id` | The VLAN id
| `name` | The VLAN name
