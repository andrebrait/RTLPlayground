/*
 * GET /mib on the exporter's port: every hardware MIB counter of every port in
 * binary, as the chip returns it. See doc/prometheus.md for the format.
 * This code is in the Public Domain
 */

#pragma codeseg BANK5
#pragma constseg BANK5

#include <stdint.h>
#include <stdbool.h>
#include "rtl837x_common.h"
#include "machine.h"
#include "metrics.h"
#include "snmp_hw.h"
#include "rtl836x_mib.h"

extern __code const struct machine machine;

/* Raise on any change that a reader of the present format would misread */
#define DUMP_VERSION 1

/* The counter set in the header: which counters follow, and in which order */
#if SOC_FAMILY == RTL836X
#define DUMP_SET 2
#define DUMP_COUNTERS RTL836X_MIB_COUNT
#define DUMP_READ(port, i, to) rtl836x_mib_read(port, i, to)
#else
#define DUMP_SET 1
#define DUMP_COUNTERS 52
#define DUMP_READ(port, i, to) snmp_hw_stat(port, i, true, true, (__xdata struct snmp_counter *)(to))
#endif

/* The next counter to send */
static __xdata uint8_t dump_port, dump_i;

static void put(__xdata uint8_t b)
{
	metrics_buf[metrics_len++] = b;
}

void metrics_dump_start(void) __banked
{
	__xdata uint8_t ports = 0;

	for (dump_port = MACHINE_MIN_PORT; dump_port <= MACHINE_MAX_PORT; dump_port++)
		if (machine.log_to_phys_port[dump_port] != NOP)
			ports++;
	put('R');
	put('M');
	put('I');
	put('B');
	put(DUMP_VERSION);
	put(DUMP_SET);
	put(ports);
	put(DUMP_COUNTERS);
	dump_port = MACHINE_MIN_PORT;
	dump_i = 0;
}

/* Appends counters at metrics_len while they fit. One that cannot be read ends
 * the answer: it is then shorter than its header says, so a reader discards it. */
void metrics_dump_fill(void) __banked
{
	while (dump_port <= MACHINE_MAX_PORT) {
		if (machine.log_to_phys_port[dump_port] == NOP) {
			dump_port++;
			continue;
		}
		if (metrics_len + 9 > METRICS_BUF_SIZE)	/* the port number and a counter */
			return;
		if (!dump_i)
			put(machine.log_to_phys_port[dump_port]);
		if (!DUMP_READ(dump_port, dump_i, metrics_buf + metrics_len))
			break;
		metrics_len += 8;
		if (++dump_i == DUMP_COUNTERS) {
			dump_i = 0;
			dump_port++;
		}
	}
	metrics_more = false;
}
