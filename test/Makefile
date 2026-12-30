.DEFAULT_GOAL := all
# Host unit-test harness for RTLPlayground firmware logic.
#
# Compiles selected firmware translation units with host gcc + AddressSanitizer,
# force-including sdcc_shim.h to erase 8051 keywords, and links them against
# mocked hardware edges (support.c). No SDCC, no flashing, no hardware.
#
#   make        build + run all tests
#   make run    run tests
#   make clean

CC       = gcc
SRCROOT  = ..
# -include shim first so __xdata/__code/__banked vanish before any firmware header.
CFLAGS   = -std=gnu11 -g -O1 -Wall -Wextra -Werror -Wno-unused-parameter -Wno-unknown-pragmas \
           -Wno-pointer-sign \
           -DRTLP_HOST_TEST \
           -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer \
           -include sdcc_shim.h -Istub -I$(SRCROOT) -I$(SRCROOT)/httpd -I$(SRCROOT)/uip -I$(SRCROOT)/machine
ifeq ($(findstring clang,$(shell $(CC) --version 2>/dev/null)),)
CFLAGS  += -Wno-builtin-declaration-mismatch
endif
LDFLAGS  = -fsanitize=address,undefined
# Firmware modules call the HOME division helpers, so every test links them.
# .EXTRA_PREREQS (GNU make 4.3+; older makes ignore it) rebuilds every
# target when they change, without adding them to $^.
LDFLAGS += $(SRCROOT)/div_small.c
.EXTRA_PREREQS = $(SRCROOT)/div_small.c
# Use the native linker's supported dead-code flag for mixed firmware benches.
# Neither GNU --gc-sections nor -no-pie is forced on non-GNU linkers.
GC_LDFLAGS := $(shell printf 'int main(void){return 0;}\n' | $(CC) -x c - -o /dev/null -Wl,--gc-sections >/dev/null 2>&1 && printf '%s' '-Wl,--gc-sections')
ifeq ($(GC_LDFLAGS),)
GC_LDFLAGS := $(shell printf 'int main(void){return 0;}\n' | $(CC) -x c - -o /dev/null -Wl,-dead_strip >/dev/null 2>&1 && printf '%s' '-Wl,-dead_strip')
endif

GC_CFLAGS := $(shell printf 'int main(void){return 0;}\n' | $(CC) -Werror -ffunction-sections -fdata-sections -x c - -c -o /dev/null >/dev/null 2>&1 && printf '%s' '-ffunction-sections -fdata-sections')

BUILDDIR = build

# The TP-Link TL-SG108PE V5, as the Makefile passes its PCB source's settings
TPLINK = -DMACHINE_CHIPSET=RTL8370 -DMACHINE_POE_PORTS=4 '-DFRIENDLY_NAME="TP-Link TL-SG108PE V5"'

# One binary per subsystem under test.
TESTS = $(BUILDDIR)/test_cmd_editor \
        $(BUILDDIR)/test_port_tables \
        $(BUILDDIR)/test_page_json \
        $(BUILDDIR)/test_httpd_tx \
        $(BUILDDIR)/test_tick_gate \
        $(BUILDDIR)/test_health_idle \
        $(BUILDDIR)/test_timer \
        $(BUILDDIR)/test_cpu_vlan_full \
        $(BUILDDIR)/test_cpu_vlan_restricted \
        $(BUILDDIR)/test_cpu_vlan_8372 \
        $(BUILDDIR)/test_nic_rx \
        $(BUILDDIR)/test_lacp \
        $(BUILDDIR)/test_lldp \
        $(BUILDDIR)/test_lldp_tx \
        $(BUILDDIR)/test_lldp_tx_unifi \
        $(BUILDDIR)/test_rtl8370n_console \
        $(BUILDDIR)/test_rtl836x_regs \
        $(BUILDDIR)/test_rtl836x_nic \
        $(BUILDDIR)/test_page_json_836x \
        $(BUILDDIR)/test_rtl836x_phy \
        $(BUILDDIR)/test_igmp \
        $(BUILDDIR)/test_uip_split $(BUILDDIR)/test_uip_split_836x \
        $(BUILDDIR)/test_rtl837x_phy

TESTS += $(BUILDDIR)/test_trap_836x $(BUILDDIR)/test_trap_837x
$(BUILDDIR)/test_trap_836x: CFLAGS += $(TPLINK)
$(BUILDDIR)/test_trap_836x $(BUILDDIR)/test_trap_837x: test_trap.c $(SRCROOT)/rtl837x_trap.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# The table tests link the register mock and one environment file; stub/
# stands in for the two headers a firmware build generates.
TABLE_ENV = support.c hw_mock.c env_tables.c $(SRCROOT)/cmd_editor.c \
            $(SRCROOT)/rtl837x_port.c $(SRCROOT)/rtl837x_pause.c $(SRCROOT)/httpd/page_impl.c \
            $(SRCROOT)/httpd/html_out.c $(SRCROOT)/machine.c $(SRCROOT)/vlan.c \
            $(SRCROOT)/rtl837x_storm.c $(SRCROOT)/rtl837x_meter.c

# rtl837x_acl.c and rtl837x_acl_cmd.c are compiled UNMODIFIED from the firmware tree.
TESTS += $(BUILDDIR)/test_acl $(BUILDDIR)/test_dhcp_snoop $(BUILDDIR)/test_storm
$(BUILDDIR)/test_acl: test_acl.c support.c hw_mock.c env_tables.c $(SRCROOT)/machine.c $(SRCROOT)/cmd_editor.c $(SRCROOT)/rtl837x_acl.c $(SRCROOT)/rtl837x_acl_cmd.c $(SRCROOT)/rtl837x_storm.c $(SRCROOT)/rtl837x_meter.c hw_mock.h | $(BUILDDIR)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@ $(LDFLAGS)

$(BUILDDIR)/test_dhcp_snoop: test_dhcp_snoop.c support.c hw_mock.c env_tables.c $(SRCROOT)/machine.c $(SRCROOT)/cmd_editor.c $(SRCROOT)/rtl837x_acl.c $(SRCROOT)/rtl837x_dhcp_snoop.c $(SRCROOT)/rtl837x_meter.c hw_mock.h | $(BUILDDIR)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@ $(LDFLAGS)

$(BUILDDIR)/test_storm: test_storm.c $(TABLE_ENV) hw_mock.h | $(BUILDDIR)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@ $(LDFLAGS)

TESTS += $(BUILDDIR)/test_rx_bounds

$(BUILDDIR)/test_rx_bounds: test_rx_bounds.c $(SRCROOT)/uip/uip_rx.h | $(BUILDDIR)
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

# trap_init() with LLDP off and on by default
TESTS += $(BUILDDIR)/test_trap_lldp0 $(BUILDDIR)/test_trap_lldp1
$(BUILDDIR)/test_trap_lldp%: test_trap_defaults.c $(SRCROOT)/rtl837x_trap.c | $(BUILDDIR)
	$(CC) $(CFLAGS) -DMACHINE_DEFAULT_LLDP=$* $< -o $@ $(LDFLAGS)

TESTS += $(BUILDDIR)/test_div_small $(BUILDDIR)/test_ntp_time
$(BUILDDIR)/test_div_small: test_div_small.c $(SRCROOT)/div_small.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)
# ntp.c is included by the test
$(BUILDDIR)/test_ntp_time: test_ntp_time.c $(SRCROOT)/ntp.c $(SRCROOT)/div_small.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

# aes_gcm.c is included by the test; regenerate the vectors with go run test/gen_gcm_vectors.go
TESTS += $(BUILDDIR)/test_aes_gcm
$(BUILDDIR)/test_aes_gcm: test_aes_gcm.c gcm_vectors.h $(SRCROOT)/crypto/aes_gcm.c $(SRCROOT)/crypto/aes_gcm.h $(SRCROOT)/crypto/gcm_kat.h | $(BUILDDIR)
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

# unifi.c and aes_gcm.c are included by the test
TESTS += $(BUILDDIR)/test_unifi
$(BUILDDIR)/test_unifi: test_unifi.c $(SRCROOT)/machine.c $(SRCROOT)/unifi.c $(SRCROOT)/unifi_apply.c $(SRCROOT)/unifi.h $(SRCROOT)/dns.h $(SRCROOT)/snmp_hw.h $(SRCROOT)/machine.h $(SRCROOT)/crypto/aes_gcm.c $(SRCROOT)/crypto/aes_gcm.h $(SRCROOT)/rtl837x_lldp.h $(SRCROOT)/poe.h | $(BUILDDIR)
	$(CC) $(CFLAGS) -DUNIFI $< $(SRCROOT)/machine.c -o $@ $(LDFLAGS)

TESTS += $(BUILDDIR)/test_cable_836x
$(BUILDDIR)/test_cable_836x: test_cable_836x.c $(SRCROOT)/rtl837x_cabletest.c $(SRCROOT)/timer.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $(TPLINK) $< $(SRCROOT)/timer.c -o $@ $(LDFLAGS)

# Prometheus exporter: metrics.c is included by the test, metrics_cli.c is linked.
TESTS += $(BUILDDIR)/test_metrics
$(BUILDDIR)/test_metrics: test_metrics.c $(SRCROOT)/metrics.c $(SRCROOT)/metrics_cli.c $(SRCROOT)/metrics_dump.c $(SRCROOT)/metrics_fdb.c $(SRCROOT)/metrics.h | $(BUILDDIR)
	$(CC) $(CFLAGS) -DPROMETHEUS test_metrics.c $(SRCROOT)/metrics_cli.c $(SRCROOT)/metrics_dump.c $(SRCROOT)/metrics_fdb.c $(SRCROOT)/machine.c -o $@ $(LDFLAGS)
TESTS += $(BUILDDIR)/test_metrics_fdb $(BUILDDIR)/test_metrics_fdb_836x
$(BUILDDIR)/test_metrics_fdb_836x: CFLAGS += $(TPLINK)
$(BUILDDIR)/test_metrics_fdb $(BUILDDIR)/test_metrics_fdb_836x: test_metrics_fdb.c test_httpd_tx.c $(SRCROOT)/metrics.c $(SRCROOT)/metrics_dump.c $(SRCROOT)/metrics_fdb.c $(SRCROOT)/metrics_tcp.c $(SRCROOT)/httpd/httpd.c $(SRCROOT)/httpd/html_out.c $(SRCROOT)/uip/uip.c $(SRCROOT)/httpd/sessions.c $(SRCROOT)/timer.c $(SRCROOT)/machine.c | $(BUILDDIR)
	$(CC) $(CFLAGS) -DPROMETHEUS $(filter-out test_httpd_tx.c,$(filter %.c,$^)) -o $@ $(LDFLAGS)
TESTS += $(BUILDDIR)/test_metrics_http
$(BUILDDIR)/test_metrics_http: test_metrics_http.c test_httpd_tx.c $(SRCROOT)/metrics_tcp.c $(SRCROOT)/httpd/httpd.c $(SRCROOT)/httpd/html_out.c $(SRCROOT)/uip/uip.c $(SRCROOT)/httpd/sessions.c $(SRCROOT)/timer.c | $(BUILDDIR)
	$(CC) $(CFLAGS) -DPROMETHEUS test_metrics_http.c $(SRCROOT)/metrics_tcp.c $(SRCROOT)/httpd/httpd.c $(SRCROOT)/httpd/html_out.c $(SRCROOT)/uip/uip.c $(SRCROOT)/httpd/sessions.c $(SRCROOT)/timer.c -o $@ $(LDFLAGS)
TESTS += $(BUILDDIR)/test_prometheus_status_json
$(BUILDDIR)/test_prometheus_status_json: test_prometheus_status_json.c test_page_json.c $(TABLE_ENV) hw_mock.h | $(BUILDDIR)
	$(CC) $(CFLAGS) -DPROMETHEUS test_prometheus_status_json.c $(filter %.c,$(TABLE_ENV)) -o $@ $(LDFLAGS)

all: run lldp-conf prometheus-gui prune-defaults snmp-gui

# The RTL836x web pages; the test carries its own 16-bit register file.
$(BUILDDIR)/test_page_json_836x: CFLAGS += $(TPLINK) -DRTLP_TEST_BOARD -ffunction-sections -fdata-sections
$(BUILDDIR)/test_page_json_836x: test_page_json_836x.c support.c env_tables.c $(SRCROOT)/cmd_editor.c $(SRCROOT)/machine.c \
                                 $(SRCROOT)/httpd/page_impl.c $(SRCROOT)/httpd/page_stp.c $(SRCROOT)/httpd/html_out.c \
                                 $(SRCROOT)/rtl836x_mib.c $(SRCROOT)/rtl836x_port.c $(SRCROOT)/vlan.c \
                                 $(SRCROOT)/rtl836x_phy.c $(SRCROOT)/rtl836x_rate.c $(SRCROOT)/snmp_hw.c \
                                 $(SRCROOT)/rtl836x_igmp.c $(SRCROOT)/rtl837x_igmp.c \
                                 $(SRCROOT)/machine/pcb/2060500741.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $(GC_CFLAGS) $^ -o $@ $(LDFLAGS) $(GC_LDFLAGS)

$(BUILDDIR):
	mkdir -p $(BUILDDIR)

# cmd_editor.c is compiled UNMODIFIED from the firmware tree.
$(BUILDDIR)/test_cmd_editor: test_cmd_editor.c support.c $(SRCROOT)/cmd_editor.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# rtl837x_port.c and httpd/page_impl.c are compiled UNMODIFIED from the firmware tree.
$(BUILDDIR)/test_port_tables: test_port_tables.c $(TABLE_ENV) hw_mock.h | $(BUILDDIR)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@ $(LDFLAGS)

$(BUILDDIR)/test_tick_gate: test_tick_gate.c support.c $(SRCROOT)/cmd_editor.c $(SRCROOT)/timer.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

$(BUILDDIR)/test_health_idle: test_health_idle.c support.c $(SRCROOT)/cmd_editor.c $(SRCROOT)/health_idle.h | $(BUILDDIR)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@ $(LDFLAGS)

# timer.c is compiled UNMODIFIED from the firmware tree.
$(BUILDDIR)/test_timer: test_timer.c support.c $(SRCROOT)/cmd_editor.c $(SRCROOT)/timer.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# The experimental console uses the same SDCC shim and a simulated SFR edge.
$(BUILDDIR)/test_rtl8370n_console: test_rtl8370n_console.c rtl8370n_hw.h $(SRCROOT)/tools/eth_console/console.c | $(BUILDDIR)
	$(CC) $(CFLAGS) -Wno-pointer-to-int-cast -Wno-int-to-pointer-cast $< -o $@ $(LDFLAGS)

# The RTL836x register primitives on a model of the RTL8370N register controller.
$(BUILDDIR)/test_rtl836x_regs: CFLAGS += $(TPLINK)
$(BUILDDIR)/test_rtl836x_regs: test_rtl836x_regs.c $(SRCROOT)/rtl836x_regs.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

# RTL836x NIC frame conversion; the register controller and the DMA engine are modelled.
$(BUILDDIR)/test_rtl836x_nic: CFLAGS += $(TPLINK)
$(BUILDDIR)/test_rtl836x_nic: test_rtl836x_nic.c $(SRCROOT)/rtl836x_nic.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $< -o $@ $(LDFLAGS)

# Port commands and their native Clause 22 PHY implementation.
$(BUILDDIR)/test_rtl836x_phy: CFLAGS += $(TPLINK) \
    -Wno-parentheses -Wno-incompatible-pointer-types -Wno-int-to-pointer-cast -Wno-pointer-to-int-cast \
    -ffunction-sections -fdata-sections
$(BUILDDIR)/test_rtl836x_phy: test_rtl836x_phy.c $(SRCROOT)/cmd_parser.c $(SRCROOT)/rtl836x_phy.c \
    $(SRCROOT)/rtl837x_cabletest.c $(SRCROOT)/timer.c $(SRCROOT)/machine.c \
    $(SRCROOT)/machine/pcb/2060500741.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $(GC_CFLAGS) $^ -o $@ $(LDFLAGS) $(GC_LDFLAGS)

# Exercise the production RX ring reader; only the hardware DMA edge is mocked.
# Discard unused TX functions so this RX fixture needs no TX register mocks.
$(BUILDDIR)/test_nic_rx: test_nic_rx.c $(SRCROOT)/rtl837x_nic.c $(SRCROOT)/rtl837x_nic.h | $(BUILDDIR)
	$(CC) $(CFLAGS) $(GC_CFLAGS) $(filter %.c,$^) -o $@ $(LDFLAGS) $(GC_LDFLAGS)

$(BUILDDIR)/test_page_json: test_page_json.c $(TABLE_ENV) hw_mock.h | $(BUILDDIR)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@ $(LDFLAGS)

TESTS += $(BUILDDIR)/test_page_json_mixed
$(BUILDDIR)/test_page_json_mixed: test_page_json.c $(TABLE_ENV) hw_mock.h | $(BUILDDIR)
	$(CC) $(CFLAGS) -DRTLP_TEST_N10G=1 $(filter %.c,$^) -o $@ $(LDFLAGS)

# rtl837x_lacp.c is compiled UNMODIFIED from the firmware tree.
$(BUILDDIR)/test_lacp: test_lacp.c $(SRCROOT)/rtl837x_lacp.c $(SRCROOT)/timer.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# The same engine in its RTL836x build, over the real RTL836x port layer and the real RMA trap; only the
# register controller (a register file), the NIC's TX edge and the console are modelled.
TESTS += $(BUILDDIR)/test_lacp_836x
$(BUILDDIR)/test_lacp_836x: CFLAGS += $(TPLINK)
$(BUILDDIR)/test_lacp_836x: test_lacp_836x.c $(SRCROOT)/machine.c $(SRCROOT)/rtl837x_lacp.c $(SRCROOT)/rtl836x_port.c $(SRCROOT)/rtl837x_trap.c $(SRCROOT)/timer.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $(GC_CFLAGS) $^ -o $@ $(LDFLAGS) $(GC_LDFLAGS)

TESTS += $(BUILDDIR)/test_stp_836x $(BUILDDIR)/test_l2_flush_836x
$(BUILDDIR)/test_stp_836x $(BUILDDIR)/test_l2_flush_836x: CFLAGS += $(TPLINK)
$(BUILDDIR)/test_stp_836x: CFLAGS += -fpack-struct=1
$(BUILDDIR)/test_stp_836x: test_stp_836x.c $(SRCROOT)/machine.c $(SRCROOT)/rtl837x_stp.c $(SRCROOT)/rtl836x_port.c $(SRCROOT)/rtl837x_trap.c $(SRCROOT)/timer.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $(GC_CFLAGS) $^ -o $@ $(LDFLAGS) $(GC_LDFLAGS)
$(BUILDDIR)/test_l2_flush_836x: test_l2_flush_836x.c $(SRCROOT)/rtl836x_port.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $(GC_CFLAGS) $^ -o $@ $(LDFLAGS) $(GC_LDFLAGS)

TESTS += $(BUILDDIR)/test_boot_defaults0 $(BUILDDIR)/test_boot_defaults1
$(BUILDDIR)/test_boot_defaults%: test_boot_defaults.c $(SRCROOT)/rtl8370_init.c $(SRCROOT)/rtl836x_phy.c $(SRCROOT)/rtl836x_port.c stub/phy_patch.h | $(BUILDDIR)
	$(CC) $(CFLAGS) $(GC_CFLAGS) $(TPLINK) -DMACHINE_DEFAULT_EEE=$* $(filter %.c,$^) -o $@ $(LDFLAGS) $(GC_LDFLAGS)

$(BUILDDIR)/test_lldp: test_lldp.c $(SRCROOT)/machine.c $(SRCROOT)/rtl837x_lldp.c $(SRCROOT)/rtl837x_lldp_tx_strings.c $(SRCROOT)/httpd/html_out.c $(SRCROOT)/timer.c fw_memset.h | $(BUILDDIR)
	$(CC) $(CFLAGS) -include fw_memset.h test_lldp.c $(SRCROOT)/machine.c $(SRCROOT)/rtl837x_lldp.c $(SRCROOT)/rtl837x_lldp_tx_strings.c $(SRCROOT)/httpd/html_out.c $(SRCROOT)/timer.c -o $@ $(LDFLAGS)

# The RTL836x receive path: the fork's validated parser in front of the
# software snooping table, whose update is stubbed
TESTS += $(BUILDDIR)/test_igmp_836x
$(BUILDDIR)/test_igmp_836x: CFLAGS += $(TPLINK)
$(BUILDDIR)/test_igmp_836x: test_igmp_836x.c $(SRCROOT)/rtl837x_igmp.c $(SRCROOT)/rtl837x_igmp.h $(SRCROOT)/rtl836x_igmp.h | $(BUILDDIR)
	$(CC) $(CFLAGS) $(GC_CFLAGS) $(filter %.c,$^) -o $@ $(LDFLAGS) $(GC_LDFLAGS)

$(BUILDDIR)/test_igmp: test_igmp.c $(SRCROOT)/rtl837x_igmp.c $(SRCROOT)/rtl837x_igmp.h | $(BUILDDIR)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@ $(LDFLAGS)

# rtl837x_phy.c is compiled UNMODIFIED; its board bring-up code is left to the linker to drop.
$(BUILDDIR)/test_rtl837x_phy: test_rtl837x_phy.c $(SRCROOT)/rtl837x_phy.c $(SRCROOT)/rtl837x_pause.c $(SRCROOT)/machine.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $(GC_CFLAGS) $^ -o $@ $(LDFLAGS) $(GC_LDFLAGS)

$(BUILDDIR)/test_uip_split_836x: CFLAGS += $(TPLINK)
$(BUILDDIR)/test_uip_split $(BUILDDIR)/test_uip_split_836x: test_uip_split.c $(SRCROOT)/uip/uip-split.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

# httpd/httpd.c, httpd/html_out.c and uip/uip.c are compiled UNMODIFIED from the firmware tree;
# this test carries the environment below them itself.
$(BUILDDIR)/test_httpd_tx: test_httpd_tx.c $(SRCROOT)/httpd/httpd.c $(SRCROOT)/httpd/html_out.c $(SRCROOT)/uip/uip.c $(SRCROOT)/timer.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@ $(LDFLAGS)
# the login sessions httpd.c calls into
$(BUILDDIR)/test_httpd_tx: $(SRCROOT)/httpd/sessions.c

# CPU VLAN initialization with full and reduced user-port ranges.
$(BUILDDIR)/test_cpu_vlan_restricted: CFLAGS += -DMACHINE_MAX_PORT=7
$(BUILDDIR)/test_cpu_vlan_8372: CFLAGS += -DMACHINE_MAX_PORT=7 -DMACHINE_MIN_PORT=3 -DRTLP_TEST_IS8373=0
$(BUILDDIR)/test_cpu_vlan_full $(BUILDDIR)/test_cpu_vlan_restricted $(BUILDDIR)/test_cpu_vlan_8372: test_cpu_vlan.c $(TABLE_ENV) | $(BUILDDIR)
	$(CC) $(CFLAGS) $(filter %.c,$^) -o $@ $(LDFLAGS)

$(BUILDDIR)/fileadder: $(SRCROOT)/tools/fileadder.c | $(BUILDDIR)
	$(CC) -g -O1 -Wall -fsanitize=address,undefined -fno-omit-frame-pointer $< -o $@ -lz

test_mirror:
	CC="$(CC)" python3 test_mirror.py

$(BUILDDIR)/test_lldp_tx: test_lldp_tx.c $(SRCROOT)/machine.c $(SRCROOT)/rtl837x_lldp.c $(SRCROOT)/rtl837x_lldp_tx_strings.c $(SRCROOT)/httpd/html_out.c $(SRCROOT)/timer.c | $(BUILDDIR)
	$(CC) $(CFLAGS) $(GC_CFLAGS) $^ -o $@ $(LDFLAGS) $(GC_LDFLAGS)

# The same frames with UniFi built in: on, the switch describes itself as one
$(BUILDDIR)/test_lldp_tx_unifi: test_lldp_tx.c $(SRCROOT)/machine.c $(SRCROOT)/rtl837x_lldp.c $(SRCROOT)/rtl837x_lldp_tx_strings.c $(SRCROOT)/httpd/html_out.c $(SRCROOT)/timer.c $(SRCROOT)/unifi.h | $(BUILDDIR)
	$(CC) $(CFLAGS) $(GC_CFLAGS) -DUNIFI $(filter %.c,$^) -o $@ $(LDFLAGS) $(GC_LDFLAGS)

run: $(TESTS) $(BUILDDIR)/fileadder snmp snmp-horaco-profile snmp-status snmp-cli snmp-replay config-replay prometheus-replay test_mirror l2-delete l2-load
	@fail=0; for t in $(TESTS); do \
		echo "=== $$t ==="; \
		$$t || fail=1; \
		echo; \
	done; \
	python3 test_fileadder.py $(BUILDDIR)/fileadder || fail=1; \
	if [ $$fail -ne 0 ]; then echo "TESTS FAILED"; exit 1; fi
	CC="$(CC)" python3 test_bringup_safety.py
	CC="$(CC)" python3 test_lacp_cli.py
	node test_mib.js
	node test_ports.js
	@echo "ALL TESTS PASSED"

# Save to flash keeps one "lldp tlv" line per TLV (html/app.js mergeConf)
NODE ?= node
lldp-conf:
	cd $(SRCROOT) && $(NODE) test/test_lldp_conf.cjs

# Save to flash leaves out settings at their board default (html/app.js pruneDefaults)
prune-defaults:
	cd $(SRCROOT) && $(NODE) test/test_prune_defaults.cjs

# Prometheus card on the System page and its saved on/off command
prometheus-gui:
	cd $(SRCROOT) && $(NODE) test/test_prometheus_gui.cjs

l2-delete:
	node test_l2_delete.cjs

l2-load:
	node test_l2_load.cjs

clean:
	rm -rf $(BUILDDIR)
	$(MAKE) -C stp clean

.PHONY: all run lldp-conf prometheus-gui prune-defaults clean test_mirror l2-delete l2-load


# SNMP host benches compile the same firmware sources; listener is opt-in here.
SNMPFLAGS = $(CFLAGS) -DSNMP
SNMPENV = $(SRCROOT)/machine.c $(SRCROOT)/snmp.c $(SRCROOT)/snmp_control.c $(SRCROOT)/uip/uip.c $(SRCROOT)/httpd/httpd.c $(SRCROOT)/httpd/html_out.c $(SRCROOT)/httpd/sessions.c $(SRCROOT)/timer.c
# Eight-port mock (logical ports 0..7); the *_nine benches keep the default 0..8.
$(BUILDDIR)/test_snmp $(BUILDDIR)/test_snmp_transport $(BUILDDIR)/test_snmp_cli: CFLAGS += -DMACHINE_MAX_PORT=7
# Six user ports (logical 3..8), as on an RTL8372 board.
$(BUILDDIR)/test_snmp_hw_six: CFLAGS += -DMACHINE_MIN_PORT=3
$(BUILDDIR)/test_snmp: test_snmp.c test_httpd_tx.c $(SNMPENV) | $(BUILDDIR)
	$(CC) $(SNMPFLAGS) test_snmp.c $(SNMPENV) -o $@ $(LDFLAGS)

$(BUILDDIR)/test_snmp_hw: test_snmp_hw.c $(SRCROOT)/snmp_hw.c $(SRCROOT)/machine.c | $(BUILDDIR)
	$(CC) $(SNMPFLAGS) test_snmp_hw.c $(SRCROOT)/machine.c -o $@ $(LDFLAGS)

$(BUILDDIR)/test_snmp_nine: test_snmp.c test_httpd_tx.c $(SNMPENV) | $(BUILDDIR)
	$(CC) $(SNMPFLAGS) -DSNMP_TEST_NINE test_snmp.c $(SNMPENV) -o $@ $(LDFLAGS)

$(BUILDDIR)/test_snmp_hw_six: test_snmp_hw.c $(SRCROOT)/snmp_hw.c $(SRCROOT)/machine.c | $(BUILDDIR)
	$(CC) $(SNMPFLAGS) test_snmp_hw.c $(SRCROOT)/machine.c -o $@ $(LDFLAGS)

.PHONY: snmp snmp-unit
snmp-unit: $(BUILDDIR)/test_snmp $(BUILDDIR)/test_snmp_nine $(BUILDDIR)/test_snmp_hw $(BUILDDIR)/test_snmp_hw_six
	$(BUILDDIR)/test_snmp
	$(BUILDDIR)/test_snmp_nine
	$(BUILDDIR)/test_snmp_hw
	$(BUILDDIR)/test_snmp_hw selector
	$(BUILDDIR)/test_snmp_hw prebusy
	$(BUILDDIR)/test_snmp_hw link
	$(BUILDDIR)/test_snmp_hw speed
	$(BUILDDIR)/test_snmp_hw admin
	$(BUILDDIR)/test_snmp_hw_six


# Exercise the actual dispatcher, ARP module and UDP service implementations.
TRANSPORTDEPS = $(SRCROOT)/syslog.c $(SRCROOT)/dhcp.c $(SRCROOT)/uip/uip_arp.c $(SRCROOT)/snmp.h
TRANSPORTENV = $(SNMPENV) $(SRCROOT)/udp_apps.c transport_arp.c \
               transport_dhcp.c $(SRCROOT)/dns.c $(SRCROOT)/ntp.c transport_syslog.c
$(BUILDDIR)/test_snmp_transport: test_snmp_transport.c test_snmp.c test_httpd_tx.c snmp_wire_fixtures.h $(TRANSPORTENV) $(TRANSPORTDEPS) | $(BUILDDIR)
	$(CC) $(SNMPFLAGS) $(GC_CFLAGS) test_snmp_transport.c $(TRANSPORTENV) -o $@ $(LDFLAGS) $(GC_LDFLAGS)
$(BUILDDIR)/test_snmp_transport_nine: test_snmp_transport.c test_snmp.c test_httpd_tx.c snmp_wire_fixtures.h $(TRANSPORTENV) $(TRANSPORTDEPS) | $(BUILDDIR)
	$(CC) $(SNMPFLAGS) -DSNMP_TEST_NINE -ffunction-sections -fdata-sections test_snmp_transport.c $(TRANSPORTENV) -o $@ $(LDFLAGS) $(GC_LDFLAGS)
snmp: snmp-unit $(BUILDDIR)/test_snmp_transport $(BUILDDIR)/test_snmp_transport_nine
	$(BUILDDIR)/test_snmp_transport
	$(BUILDDIR)/test_snmp_transport_nine

# Real HORACO profile compatibility; all hardware access is mocked.
$(BUILDDIR)/test_snmp_horaco_profile: test_snmp_horaco_profile.c test_snmp.c test_httpd_tx.c $(SNMPENV) $(SRCROOT)/machine/pcb/PCB_SWTG118AS_V2_0_16029.c | $(BUILDDIR)
	$(CC) $(SNMPFLAGS) -DMACHINE_CHIPSET=RTL8373 '-DFRIENDLY_NAME="MOKERLINK ZX-SWTGW218AS"' test_snmp_horaco_profile.c $(SNMPENV) $(SRCROOT)/machine/pcb/PCB_SWTG118AS_V2_0_16029.c -o $@ $(LDFLAGS)
.PHONY: snmp-horaco-profile
snmp-horaco-profile: $(BUILDDIR)/test_snmp_horaco_profile
	$(BUILDDIR)/test_snmp_horaco_profile

# Stage C: actual runtime snapshot and information.json serialization.
$(BUILDDIR)/test_snmp_status_json: test_snmp_status_json.c test_page_json.c $(TABLE_ENV) $(SRCROOT)/snmp.c $(SRCROOT)/snmp_control.c | $(BUILDDIR)
	$(CC) $(SNMPFLAGS) $(GC_CFLAGS) $(filter-out test_page_json.c,$(filter %.c,$^)) -o $@ $(LDFLAGS) $(GC_LDFLAGS)
.PHONY: snmp-status
snmp-status: $(BUILDDIR)/test_snmp_status_json
	$(BUILDDIR)/test_snmp_status_json

.PHONY: snmp-status-gui
snmp-status-gui:
	cd $(SRCROOT) && $(NODE) test/test_snmp_status_gui.cjs

# Live community/ACL and timestamp behavior with the real packet engine.
$(BUILDDIR)/test_snmp_cli: test_snmp_cli.c test_snmp.c test_httpd_tx.c $(SNMPENV) | $(BUILDDIR)
	$(CC) $(SNMPFLAGS) test_snmp_cli.c $(SNMPENV) -o $@ $(LDFLAGS)
.PHONY: snmp-cli
snmp-cli: $(BUILDDIR)/test_snmp_cli
	$(BUILDDIR)/test_snmp_cli

# Preserve the full SNMP suites as an explicit CI entry point.
.PHONY: snmp-all snmp-replay snmp-gui
snmp-all: snmp snmp-horaco-profile snmp-status snmp-cli snmp-replay snmp-gui
snmp-replay:
	cd $(SRCROOT) && REPLAY_CC="$(CC)" python3 test/test_snmp_control_replay.py
snmp-gui:
	cd $(SRCROOT) && $(NODE) test/test_snmp_status_gui.cjs
	cd $(SRCROOT) && $(NODE) test/test_snmp_switch_gui.cjs
	cd $(SRCROOT) && $(NODE) test/test_snmp_switch_save.cjs
	cd $(SRCROOT) && $(NODE) test/test_snmp_privacy_gui.cjs

$(addprefix $(BUILDDIR)/,test_snmp test_snmp_nine test_snmp_horaco_profile test_snmp_status_json test_snmp_cli test_snmp_transport test_snmp_transport_nine): snmp_setup.h $(SRCROOT)/snmp_internal.h $(SRCROOT)/snmp.h

.PHONY: config-replay
config-replay:
	cd $(SRCROOT) && CC="$(CC)" python3 test/test_config_replay.py

.PHONY: test_lag_tokens
test_lag_tokens:
	CC="$(CC)" python3 test_lag_tokens.py

run: test_lag_tokens
.PHONY: prometheus-replay
prometheus-replay:
	cd $(SRCROOT) && CC="$(CC)" python3 test/test_prometheus_replay.py

# The STP simulator has its own Makefile: 67 scenarios against rtl837x_stp.c and its CLI
.PHONY: stp-sim
stp-sim:
	$(MAKE) -C stp CC="$(CC)"

run: stp-sim

.PHONY: test_bw_cli
test_bw_cli:
	CC="$(CC)" python3 test_bw_cli.py

run: test_bw_cli
.PHONY: test_igmp_cli
test_igmp_cli:
	CC="$(CC)" python3 test_igmp_cli.py

run: test_igmp_cli
.PHONY: test_cable_cli
test_cable_cli:
	CC="$(CC)" python3 test_cable_cli.py

run: test_cable_cli

.PHONY: test_management_vlan
test_management_vlan:
	CC="$(CC)" python3 test_management_vlan.py

run: test_management_vlan

.PHONY: test_eth_console
test_eth_console:
	python3 -m unittest -v test_eth_console

run: test_eth_console

.PHONY: test_config_merge
test_config_merge:
	node test_config_merge.js

run: test_config_merge

.PHONY: startup-config
startup-config:
	python3 test_startup_crlf.py

run: startup-config
