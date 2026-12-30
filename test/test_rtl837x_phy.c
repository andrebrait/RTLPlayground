/* "port <n> fc on|off" against the real speed and duplex setters: the pause
 * advertisement a port was given stays through every later change. The PHYs are
 * a register file; the setters are the firmware's. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "rtl837x_common.h"
#include "rtl837x_sfr.h"
#include "rtl837x_regs.h"
#include "rtl837x_phy.h"
#include "rtl837x_pause.h"
#include "cmd_parser.h"
#include "phy.h"

#define PORT 2		/* a copper port without a 10G PHY */
#define SFP_PORT MAC_SDS1
#define PAUSE (PHY_ANEG_PAUSE | PHY_ANEG_ASYM_PAUSE)

const struct machine machine = {
	.log_to_phys_port = {1, 2, 3, 4, 5, 6, 7, 8, 9},
	.sds_settings[1] = { .usage = SDS_SFP },
};
struct machine_runtime machine_detected;
uint8_t sfr_data[4], err_status;
volatile uint16_t SFR_DATA_U16;
void delay(uint16_t t) { (void)t; }
static uint16_t regs[32][65536];
static int resets;

void print_string(const char *s) { (void)s; }
void write_char(char c) { (void)c; }
void print_phys_port(uint8_t port) { (void)port; }
void reg_read_m(uint16_t reg) { (void)reg; }
void phy_read(uint8_t phy, uint8_t dev, uint16_t reg)
{
	if (phy != PORT)
		printf("FAIL  read of PHY %u\n", phy);
	SFR_DATA_U16 = regs[dev][reg];
}
void phy_write(uint8_t phy, uint8_t dev, uint16_t reg, uint16_t v)
{
	(void)phy;
	regs[dev][reg] = v;
	if (dev == PHY_MMD31 && reg == 0xa610 && (v & 0x8000))
		resets++;
}
void phy_modify(uint8_t phy, uint8_t dev, uint16_t reg, uint16_t mask, uint16_t set)
{
	phy_write(phy, dev, reg, (regs[dev][reg] & ~mask) | set);
}

static int fails;
#define CHECK(c, msg) do { if (c) printf("PASS  %s\n", msg); else { printf("FAIL  %s\n", msg); fails++; } } while (0)

int main(void)
{
	static const uint8_t speeds[] = { PHY_SPEED_AUTO, PHY_SPEED_10M, PHY_SPEED_100M, PHY_SPEED_1G, PHY_SPEED_2G5, PHY_SPEED_5G, PHY_SPEED_10G };
	int on, i, duplex, kept;

	for (on = 0; on < 2; on++) {
		uint16_t want = on ? PHY_ANEG_PAUSE : 0;

		regs[PHY_MMD_AN][PHY_ANEG_ADV] = 0x11e1 | (on ? 0 : PHY_ANEG_PAUSE);
		port_pause_set(PORT, on);
		CHECK((regs[PHY_MMD_AN][PHY_ANEG_ADV] & PAUSE) == want, on ? "fc on advertises symmetric pause" : "fc off advertises none");
		kept = 1;
		phy_settings.port = PORT;
		for (i = 0; i < (int)sizeof(speeds); i++)
			for (duplex = 0; duplex < 3; duplex++) {
				phy_settings.speed = speeds[i];
				phy_settings.duplex = duplex;
				phy_set_speed();
				kept &= (regs[PHY_MMD_AN][PHY_ANEG_ADV] & PAUSE) == want;
				phy_settings.duplex = duplex & 1;
				phy_set_duplex();
				kept &= (regs[PHY_MMD_AN][PHY_ANEG_ADV] & PAUSE) == want;
			}
		CHECK(kept, on ? "and stays on through every speed and duplex" : "and stays off through every speed and duplex");
	}

	i = resets;
	port_pause_set(PORT, true);
	CHECK(resets == i, "the setting the port already has leaves the link alone");
	CHECK(err_status == ERR_OK, "a copper port accepts the command");
	port_pause_set(SFP_PORT, false);
	CHECK(err_status != ERR_OK && !(phy_pause_off >> SFP_PORT & 1), "an SFP port refuses it, with an error");

	printf(fails ? "\n%d FAILED\n" : "\nALL PASS\n", fails);
	return fails != 0;
}
