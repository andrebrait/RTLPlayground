/* GET /fdb and GET /mib on METRICS_PORT through the real metrics.c, metrics_fdb.c,
 * metrics_dump.c, metrics_tcp.c, httpd.c and uIP: a full MAC table, an empty
 * one, a client that reads slowly, one that goes away in the middle, a table or
 * a counter that does not answer. Built once for each SoC family. */
#define STREAM_MAX 131072
#define main httpd_tx_main
#define reg_read_m httpd_tx_reg_read_m
#include "test_httpd_tx.c"
#undef reg_read_m
#undef main
#include "metrics.h"
#include "machine.h"
#include "rtl837x_sfr.h"
#include "snmp_hw.h"
#include "sfp.h"
#include "ntp.h"
#include "rtl836x_regs.h"
#include "rtl836x_mib.h"

const struct machine machine = { .machine_name = "TEST", .log_to_phys_port = {1, 2, 4, 3, 5, 6, 7, 8, NOP} };	/* NOP prints as 255, the longest port */

/* What metrics.c links against besides the MAC table */
uint8_t sfp_pins_last = 0xff, sfp_options[2], sfp_buf[16];
char sfp_module_vendor[2][17], sfp_module_model[2][17], sfp_module_serial[2][17];
char port_names[9][PORT_NAME_SIZE], hostname[24] = "sw";
struct uip_eth_addr uip_ethaddr;
struct ntp_state ntp_state;
bool snmp_hw_link(uint8_t port, uint32_t *v) { (void)port; (void)v; return false; }
bool snmp_hw_speed(uint8_t port, uint16_t *v) { (void)port; (void)v; return false; }
bool snmp_hw_admin(uint8_t port, uint8_t *v) { (void)port; (void)v; return false; }
/* A counter's value names its port and index, in both 32-bit words */
static int bad_port = -1, bad_counter;
static bool counter(uint8_t port, uint8_t i, uint8_t *to)
{
	uint8_t w[8] = { 0x81, port, 0, i, 0xf2, port, 1, i };

	if (port == bad_port && i == bad_counter)
		return false;
	memcpy(to, w, 8);
	return true;
}
bool snmp_hw_stat(uint8_t p, uint8_t s, bool h, bool l, struct snmp_counter *c) { return s < 52 && h && l && counter(p, s, c->bytes); }
bool rtl836x_mib_read(uint8_t p, uint8_t i, uint8_t *v) { return p < 8 && i < RTL836X_MIB_COUNT && counter(p, i, v); }
bool sfp_read_block(uint8_t s, uint8_t r, uint8_t l) { (void)s; (void)r; (void)l; return false; }

#if SOC_FAMILY == RTL836X
#define SLOTS RTL836X_LUT_SIZE
#else
#define SLOTS 0x1000
#endif

static struct slot { bool used, aged, is_static; uint8_t mac[6], port; uint16_t vid; } table[SLOTS];
static int lookups, fail_after;	/* the table stops answering after this many lookups, 0 = never */

/* The ASIC's search: the first entry at or after idx, else the first one */
static int search(int idx)
{
	for (int i = 0; i < SLOTS; i++)
		if (table[(idx + i) % SLOTS].used)
			return (idx + i) % SLOTS;
	return -1;
}

#if SOC_FAMILY == RTL836X
uint16_t lut_words[6], lut_entry;

int8_t lut_read(uint16_t idx, uint8_t command)
{
	int e = search(idx);
	uint8_t port = table[e < 0 ? 0 : e].port == CPU_LOGICAL_PORT ? 10 : table[e < 0 ? 0 : e].port;	/* the chip's own CPU port */

	assert(command == TABLE_ACCESS_LUT_NEXT_UC && idx <= SLOTS);
	if (fail_after && ++lookups > fail_after)
		return -1;
	if (idx >= SLOTS || e < 0)
		return 0;
	lut_entry = e;
	if (table[e].aged)
		return 0;	/* found, but its age has run out */
	for (int i = 0; i < 6; i += 2)
		lut_words[2 - i / 2] = table[e].mac[i] << 8 | table[e].mac[i + 1];
	lut_words[3] = 0x4000 | (port & 8) << 12 | table[e].vid;
	lut_words[4] = 0x0800 | (port & 7) << 8;
	lut_words[5] = table[e].is_static ? 0x0020 : 0;
	return 1;
}

void reg_read_m(uint16_t reg) { (void)reg; sfr_data[0] = sfr_data[1] = sfr_data[2] = sfr_data[3] = 0; }
#else
volatile uint8_t SFR_DATA_24, SFR_DATA_16, SFR_DATA_8, SFR_DATA_0;
static uint32_t data_0, ctrl, out_a, out_b, out_c;
static uint16_t learned[9];

void reg_read_m(uint16_t reg)
{
	uint32_t v = 0;

	if (reg == RTL837X_TBL_CTRL)
		v = ctrl;
	else if (reg == RTL837x_TBL_DATA_0)
		v = data_0;
	else if (reg == RTL837x_L2_DATA_OUT_A)
		v = out_a;
	else if (reg == RTL837x_L2_DATA_OUT_B)
		v = out_b;
	else if (reg == RTL837x_L2_DATA_OUT_C)
		v = out_c;
	else if (reg >= RTL837X_L2_LRN_PORT_CONSTRT_CNT && reg < RTL837X_L2_LRN_PORT_CONSTRT_CNT + 36)
		v = 0xffffe000 | learned[(reg - RTL837X_L2_LRN_PORT_CONSTRT_CNT) / 4];
	sfr_data[0] = v >> 24; sfr_data[1] = v >> 16; sfr_data[2] = v >> 8; sfr_data[3] = v;
}

void reg_write(uint16_t reg)
{
	uint32_t v = (uint32_t)SFR_DATA_24 << 24 | (uint32_t)SFR_DATA_16 << 16 | SFR_DATA_8 << 8 | SFR_DATA_0;
	int e;

	if (reg == RTL837x_TBL_DATA_0)
		data_0 = v;
	if (reg != RTL837X_TBL_CTRL)
		return;
	assert((v & 0xffff) == (TBL_L2_UNICAST << 8 | TBL_EXECUTE));
	assert((data_0 >> 14 & 0x1f) == TBL_LUTREAD_NEXT_L2UC);
	ctrl = v;
	if (fail_after && ++lookups > fail_after)
		return;			/* the busy bit stays */
	ctrl &= ~TBL_EXECUTE;
	e = search(v >> 16);
	data_0 = (data_0 & ~0xfffu) | (e < 0 ? v >> 16 : (uint32_t)e);
	out_a = out_b = out_c = 0;
	if (e < 0)
		return;
	out_a = (uint32_t)table[e].mac[2] << 24 | table[e].mac[3] << 16 | table[e].mac[4] << 8 | table[e].mac[5];
	out_b = (uint32_t)(table[e].port & 3) << 30 | (table[e].aged ? 0 : 0x20000000) | (uint32_t)table[e].vid << 16 | table[e].mac[0] << 8 | table[e].mac[1];
	out_c = (table[e].is_static ? 0x10000 : 0) | table[e].port >> 2;
}
#endif

static void put(int slot, uint8_t port, uint16_t vid, bool is_static)
{
	struct slot s = { true, false, is_static, {0x1c, 0x2a, 0xa3, slot >> 16, slot >> 8, slot}, port, vid };
	table[slot] = s;
}

static void table_reset(void)
{
	memset(table, 0, sizeof(table));
	lookups = fail_after = 0;
#if SOC_FAMILY == RTL837X
	data_0 = ctrl = 0;
#endif
}

static bool exporter_closed(void)
{
	for (int c = 0; c < UIP_CONNS; c++)
		if (uip_conns[c].lport == HTONS(METRICS_PORT)
		    && (uip_conns[c].tcpstateflags & UIP_TS_MASK) == UIP_ESTABLISHED)
			return false;
	return true;
}

static void get(const char *path, uint16_t window)
{
	char req[64];

	cli_dport = METRICS_PORT;
	session_start(window);
	snprintf(req, sizeof(req), "GET %s HTTP/1.1\r\nHost: sw\r\n\r\n", path);
	client_send(TCP_ACK | TCP_PSH, req, strlen(req));
}

static const char *finish(uint16_t window)
{
	for (int i = 0; i < 4000 && !exporter_closed(); i++)
		client_ack(window);
	assert(stream_len < STREAM_MAX);
	stream[stream_len] = 0;
	return (const char *)stream + (body_offset() < 0 ? 0 : body_offset());
}

/* The body is every used slot in order, then the end line */
static bool body_is_table(const char *p)
{
	char line[40];
	int n = 0;

	for (int i = 0; i < SLOTS; i++) {
		if (!table[i].used || table[i].aged)
			continue;
		snprintf(line, sizeof(line), "%02x%02x%02x%02x%02x%02x %d %d %c\n",
			 table[i].mac[0], table[i].mac[1], table[i].mac[2], table[i].mac[3], table[i].mac[4],
			 table[i].mac[5], table[i].vid, table[i].port == CPU_LOGICAL_PORT ? CPU_PHYSICAL_PORT
			 : machine.log_to_phys_port[table[i].port], table[i].is_static ? 's' : 'd');
		if (strncmp(p, line, strlen(line)))
			return false;
		p += strlen(line);
		n++;
	}
	snprintf(line, sizeof(line), "end %d\n", n);
	return !strcmp(p, line);
}

static void fill_table(void)
{
	table_reset();
	for (int i = 0; i < SLOTS; i++)
		put(i, MACHINE_MIN_PORT + i % (MACHINE_MAX_PORT - MACHINE_MIN_PORT + 1), 4094 - i % 3, i % 7 == 0);
}

#if SOC_FAMILY == RTL836X
#define COUNTERS 58
#else
#define COUNTERS 52
#endif
#define PORTS 8		/* of the 9 the RTL837x has, one is not on the board */
#define CELL(port, i) (8 + (port) * (1 + 8 * COUNTERS) + 1 + 8 * (i))

/* The whole answer: the header, then each port's number and counters */
static bool body_is_dump(const char *p)
{
	const uint8_t head[8] = { 'R', 'M', 'I', 'B', 1, SOC_FAMILY == RTL836X ? 2 : 1, PORTS, COUNTERS };
	uint8_t v[8];

	if (stream_len - body_offset() != CELL(PORTS, 0) - 1 || memcmp(p, head, 8))
		return false;
	for (int n = 0; n < PORTS; n++) {
		if (p[CELL(n, 0) - 1] != machine.log_to_phys_port[MACHINE_MIN_PORT + n])
			return false;
		for (int i = 0; i < COUNTERS; i++) {
			counter(MACHINE_MIN_PORT + n, i, v);
			if (memcmp(p + CELL(n, i), v, 8))
				return false;
		}
	}
	return true;
}

static void test_dump(void)
{
	const char *body;

	get("/mib", MSS_FULL);
	body = finish(MSS_FULL);
	CHECK(!memcmp(stream, "HTTP/1.1 200 OK\r\n", 17) && strstr((char *)stream, "\r\nContent-Type: application/octet-stream\r\n\r\n")
	      && body_is_dump(body), "mib_complete: every counter of every port, once, in order");
	printf("  %d bytes in all\n", stream_len);

	get("/mib", 200);
	stream_len -= last_tx_len;	/* the first segment is lost */
	cli_rcv_nxt -= last_tx_len;
	for (int i = 0; i < (UIP_RTO + 2) * UIP_RTO_PERIODS; i++)
		run_periodic(1);
	CHECK(body_is_dump(finish(200)), "mib_slow_reader: a small window, pauses and a lost segment change nothing");

	get("/mib", MSS_FULL);
	client_ack(MSS_FULL);
	client_send(TCP_RST | TCP_ACK, NULL, 0);
	CHECK(exporter_closed() && !body_is_dump((char *)stream + body_offset()), "mib_disconnect: a reset in the middle frees the exporter's connection");
	cli_sport++;
	get("/mib?target=sw", MSS_FULL);
	CHECK(body_is_dump(finish(MSS_FULL)), "mib_query: the next request starts from the top, and a query is ignored");

	int differ = 0;
	for (int i = 0; i < 3; i++) {	/* the first counter, one in the middle, the last */
		bad_port = MACHINE_MIN_PORT + i * (PORTS - 1) / 2;
		bad_counter = i * (COUNTERS - 1) / 2;
		get("/mib", MSS_FULL);
		body = finish(MSS_FULL);
		differ += memcmp(body, "RMIB", 4) || stream_len - body_offset() != CELL(i * (PORTS - 1) / 2, bad_counter);
	}
	bad_port = -1;
	CHECK(!differ, "mib_unreadable: a counter that cannot be read cuts the answer short of its header");

	get("/mibs", MSS_FULL);
	finish(MSS_FULL);
	CHECK(!memcmp(stream, "HTTP/1.1 404", 12), "mib_other_path: a longer path is not /mib");
}

int main(void)
{
	const char *body;
	int before;

	prometheus_enabled = 1;
	test_dump();

	table_reset();
	put(3, MACHINE_MIN_PORT, 1, false);
	put(0x7ff, MACHINE_MAX_PORT, 4094, false);
	put(0x800, CPU_LOGICAL_PORT, 20, true);
	put(SLOTS - 1, MACHINE_MIN_PORT + 1, 300, false);
	get("/fdb", MSS_FULL);
	body = finish(MSS_FULL);
	CHECK(!memcmp(stream, "HTTP/1.1 200 OK\r\n", 17) && strstr((char *)stream, "\r\nContent-Type: text/plain\r\n\r\n")
	      && body_is_table(body), "fdb_entries: MAC, VLAN, port and type of each entry, up to the last index");

	table_reset();
	put(0x123, CPU_LOGICAL_PORT, 1, true);
	get("/fdb", MSS_FULL);
	CHECK(body_is_table(finish(MSS_FULL)), "fdb_nothing_learned: the switch's own address and the end line");
#if SOC_FAMILY == RTL836X
	table_reset();
	get("/fdb", MSS_FULL);
	CHECK(!strcmp(finish(MSS_FULL), "end 0\n"), "fdb_empty: an empty table is the end line alone");
#endif

	fill_table();
	get("/fdb", MSS_FULL);
	CHECK(body_is_table(finish(MSS_FULL)), "fdb_full: every entry of a full table arrives once, in order");
	printf("  full table: %d bytes in all\n", stream_len);

#if SOC_FAMILY == RTL836X
	table[50].aged = table[SLOTS - 1].aged = true;
	get("/fdb", MSS_FULL);
	CHECK(body_is_table(finish(MSS_FULL)), "fdb_aged: an entry that has just aged out does not end the table");
	fill_table();
#else
	table[50].aged = true;
	get("/fdb", MSS_FULL);
	body = finish(MSS_FULL);
	CHECK(strstr(body, " d\n") && !strstr(body, "end "), "fdb_invalid: an invalid answer in mid-table does not pass for its end");
	fill_table();
	table[0].aged = true;
	get("/fdb", MSS_FULL);
	CHECK(!strstr(finish(MSS_FULL), "end "), "fdb_invalid_first: nor does an invalid first answer");
	fill_table();
#endif

	/* the longest lines, starting at every distance from the end of the buffer */
	before = 0;
	for (int shorter = 0; shorter < 24; shorter++) {
		table_reset();
		for (int i = 0; i < 100; i++)
			put(i, i < shorter ? 0 : 8, i < shorter ? 1 : 4094, false);
		get("/fdb", MSS_FULL);
		before += body_is_table(finish(MSS_FULL));
	}
	CHECK(before == 24, "fdb_line_max: the longest line never passes the end of the buffer");
	fill_table();

	get("/fdb", 200);
	for (int i = 0; i < 40; i++)
		run_periodic(1);		/* the client takes its time */
	CHECK(body_is_table(finish(200)), "fdb_slow_reader: a small window and pauses change nothing");

	get("/fdb", MSS_FULL);
	client_ack(MSS_FULL);
	client_send(TCP_RST | TCP_ACK, NULL, 0);
	CHECK(exporter_closed(), "fdb_disconnect: a reset in the middle frees the exporter's connection");
	table_reset();
	put(9, MACHINE_MIN_PORT, 1, false);
	cli_sport++;
	get("/fdb", MSS_FULL);
	CHECK(body_is_table(finish(MSS_FULL)), "the next request starts from the top of the table");

	fill_table();
	get("/fdb", MSS_FULL);
	before = stream_len;
	run_periodic((UIP_RTO + 2) * UIP_RTO_PERIODS * 200);	/* the client is gone without a word */
	CHECK(stream_len >= before && exporter_closed(), "fdb_vanished_client: the retransmissions end and the connection is given back");

	fill_table();
	fail_after = 100;
	get("/fdb", MSS_FULL);
	body = finish(MSS_FULL);
	CHECK(strstr(body, " d\n") && !strstr(body, "end "), "fdb_table_stuck: a table that stops answering ends the reply without the end line");
	table_reset();

	put(9, MACHINE_MIN_PORT, 1, false);
	get("/fdb?target=sw", MSS_FULL);
	CHECK(body_is_table(finish(MSS_FULL)), "fdb_query: a query is ignored, as /metrics ignores unknown ones");
	get("/fdbx", MSS_FULL);
	finish(MSS_FULL);
	CHECK(!memcmp(stream, "HTTP/1.1 404", 12), "fdb_other_path: a longer path is not /fdb");
	prometheus_enabled = 0;
	get("/fdb", MSS_FULL);
	finish(MSS_FULL);
	CHECK(!stream_len, "fdb_disabled: the port resets connections while the exporter is off");
	prometheus_enabled = 1;

#if SOC_FAMILY == RTL837X
	learned[0] = 0x1040;
	learned[7] = 7;
#endif
	get("/metrics", MSS_FULL);
	body = finish(MSS_FULL);
#if SOC_FAMILY == RTL837X
	CHECK(strstr(body, "# TYPE rtlplayground_fdb_learned_entries gauge\n"
		     "rtlplayground_fdb_learned_entries{device=\"lan1\"} 4160\n")
	      && strstr(body, "rtlplayground_fdb_learned_entries{device=\"lan8\"} 7\n"), "fdb_gauge: the learned entries of each port");
#else
	CHECK(!strstr(body, "fdb_learned"), "fdb_gauge: no gauge where the chip has no known counter");
#endif
	printf("\n%s (%d failure%s)\n", failures ? "BENCH: FAILURES" : "BENCH: ALL PASS", failures, failures == 1 ? "" : "s");
	return failures ? 1 : 0;
}
