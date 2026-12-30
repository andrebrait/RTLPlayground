/*
 * GET /fdb on the exporter's port: the unicast MAC table as text, one line per
 * entry, generated a buffer at a time while it is sent. See doc/prometheus.md.
 * This code is in the Public Domain
 */

#pragma codeseg BANK4
#pragma constseg BANK4

#include <stdint.h>
#include <stdbool.h>
#include "rtl837x_common.h"
#include "rtl837x_sfr.h"
#include "rtl837x_regs.h"
#include "machine.h"
#include "rtl836x_regs.h"
#include "metrics.h"
#include "page_impl.h"

extern __code const struct machine machine;
extern __xdata uint8_t sfr_data[4];

/* metrics.c's writers: not banked, so declared here and not in metrics.h */
void metrics_put_str(__code const char *s);
void metrics_put_u32(__xdata uint32_t v, __xdata uint8_t decimals);
void metrics_put_hex(uint8_t b);

/* The longest line, "aabbccddeeff 4094 255 s\n": 255 is the number of an unused port */
#define FDB_LINE_MAX 24

/* The table index to search from, and the entries sent so far */
static __xdata uint16_t fdb_pos, fdb_count;
/* The entry fdb_next() found; its counters stay in XDATA, internal RAM is short */
static __xdata uint8_t fdb_mac[6], fdb_port, fdb_i;
static __xdata uint16_t fdb_vid;
static __xdata bool fdb_static;

enum { FDB_END, FDB_ENTRY, FDB_ERROR };

/* The next entry at or after fdb_pos, found by the ASIC's own search, so the
 * cost follows the entries in use, not the size of the table. */
#if SOC_FAMILY == RTL836X
static uint8_t fdb_next(void)
{
	int8_t found;

	do {
		lut_entry = 0xffff;	/* stays so when the search finds nothing */
		found = lut_read(fdb_pos, TABLE_ACCESS_LUT_NEXT_UC);
		if (found < 0)
			return FDB_ERROR;
		if (lut_entry == 0xffff || lut_entry < fdb_pos)
			return FDB_END;
		fdb_pos = lut_entry + 1;
	} while (!found);	/* past entries that have just aged out */
	for (fdb_i = 0; fdb_i < 6; fdb_i += 2) {
		fdb_mac[fdb_i] = lut_words[2 - (fdb_i >> 1)] >> 8;
		fdb_mac[fdb_i + 1] = lut_words[2 - (fdb_i >> 1)];
	}
	fdb_vid = lut_words[3] & 0x0fff;
	fdb_port = ((lut_words[4] >> 8) & 7) | ((lut_words[3] >> 12) & 8);
	if (fdb_port == RTL836X_CPU_PORT)
		fdb_port = CPU_LOGICAL_PORT;
	fdb_static = !!(lut_words[5] & 0x0020);
	return FDB_ENTRY;
}
#else
#define FDB_TABLE_SIZE 0x1000
static __xdata uint16_t fdb_idx;

static uint8_t fdb_ready(void)
{
	fdb_i = 0;
	do {
		reg_read_m(RTL837X_TBL_CTRL);
		if (!(sfr_data[3] & TBL_EXECUTE))
			return 1;
	} while (++fdb_i);
	return 0;
}

static uint8_t fdb_next(void)
{
	if (fdb_pos >= FDB_TABLE_SIZE)
		return FDB_END;
	if (!fdb_ready())
		return FDB_ERROR;
	reg_read_m(RTL837x_TBL_DATA_0);
	REG_WRITE(RTL837x_TBL_DATA_0, sfr_data[0], sfr_data[1] & 0xf8, sfr_data[2] | (TBL_LUTREAD_NEXT_L2UC << 6), sfr_data[3]);
	REG_WRITE(RTL837X_TBL_CTRL, fdb_pos >> 8, fdb_pos, TBL_L2_UNICAST, TBL_EXECUTE);
	if (!fdb_ready())
		return FDB_ERROR;
	reg_read_m(RTL837x_TBL_DATA_0);
	fdb_idx = ((uint16_t)(sfr_data[2] & 0x0f) << 8) | sfr_data[3];
	if (fdb_idx < fdb_pos)
		return FDB_END;		/* the search wrapped round */
	fdb_pos = fdb_idx + 1;
	reg_read_m(RTL837x_L2_DATA_OUT_B);
	if (!(sfr_data[0] & 0x20))
		return fdb_count ? FDB_ERROR : FDB_END;	/* nothing found: only an empty table is sure */
	fdb_vid = ((uint16_t)(sfr_data[0] & 0x0f) << 8) | sfr_data[1];
	fdb_mac[0] = sfr_data[2];
	fdb_mac[1] = sfr_data[3];
	fdb_port = sfr_data[0] >> 6;
	reg_read_m(RTL837x_L2_DATA_OUT_A);
	for (fdb_i = 0; fdb_i < 4; fdb_i++)
		fdb_mac[fdb_i + 2] = sfr_data[fdb_i];
	reg_read_m(RTL837x_L2_DATA_OUT_C);
	fdb_port |= (sfr_data[3] & 3) << 2;
	fdb_static = sfr_data[1] & 1;
	return FDB_ENTRY;
}
#endif

void metrics_fdb_start(void)
{
	fdb_pos = fdb_count = 0;
}

/* Appends lines at metrics_len while they fit. The "end" line is left out when
 * the table does not answer, so the reader can tell a cut table from a whole one. */
void metrics_fdb_fill(void)
{
	uint8_t got;

	while (metrics_len + FDB_LINE_MAX <= METRICS_BUF_SIZE) {
		got = fdb_next();
		if (got != FDB_ENTRY) {
			if (got == FDB_END) {
				metrics_put_str("end ");
				metrics_put_u32(fdb_count, 0);
				metrics_put_str("\n");
			}
			metrics_more = false;
			return;
		}
		fdb_count++;
		for (fdb_i = 0; fdb_i < 6; fdb_i++)
			metrics_put_hex(fdb_mac[fdb_i]);
		metrics_put_str(" ");
		metrics_put_u32(fdb_vid, 0);
		metrics_put_str(" ");
		metrics_put_u32(fdb_port == CPU_LOGICAL_PORT ? CPU_PHYSICAL_PORT : machine.log_to_phys_port[fdb_port], 0);
		metrics_put_str(fdb_static ? " s\n" : " d\n");
	}
}
