#define MACHINE_CHIPSET RTL8370
#define MACHINE_POE_PORTS 4
#include "machine_defs.h"
#include "rtl836x_regs.h"
#include "poe.h"

extern __xdata uint8_t sfr_data[4];

/* Front port N = chip port N-1. The identity block at 0x1fc000 and the TP-Link
 * settings at 0x1ff000 are only read: every flash writer stays below 0x100000. */
__code const struct machine machine = {
	MACHINE_COMMON_SETTING,
	.log_to_phys_port = {1, 2, 3, 4, 5, 6, 7, 8, NOP},
	.reset_pin = GPIO_NA,	/* the default 0 is a real GPIO */
	.mac_flash_offset = 0x1fc000,
};

/* What MACHINE_CUSTOM_INIT() does, written out for the comments and the loop */
#pragma codeseg BANK2
#pragma constseg BANK2
void machine_custom_init(void) __banked
{
	/* Each port LED is bi-colour between LED1 (green) and LED2 (orange) */
	REG_SET(RTL836X_REG_LED_CONFIGURATION, 0x0960);	/* LED1 Spd1000/Act, LED2 Spd100(10)/Act */
	REG_SET(RTL836X_REG_CPU_FORCE_LED0_CFG0, 0);
	REG_SET(RTL836X_REG_CPU_FORCE_LED1_CFG0, 0);
	REG_SET(RTL836X_REG_CPU_FORCE_LED2_CFG0, 0);

	/*
	 * GPIO 1, 5, 8, 9 enable PoE on ports 1-4 (high = on), 7 is the PoE MCU line, 2 the PoE LEDs.
	 * Output value, then output enable, then GPIO mode, so no line glitches low; without the
	 * mode bits these pins are LED outputs and port 2's PoE enable follows a port LED.
	 */
	for (uint16_t r = RTL836X_REG_GPIO_67C_O_X0; r <= RTL836X_REG_GPIO_MODE_67C_X0; r += 4) {
		reg_read_m(r);
		sfr_mask_data(1, 0, 0x03);
		sfr_mask_data(0, 0, 0xa6);
		reg_write_m(r);
	}
}

static __code const uint16_t poe_gpio[MACHINE_POE_PORTS] = {0x0002, 0x0020, 0x0100, 0x0200};

bool poe_port_set(uint8_t port, __xdata bool enabled) __banked
{
	if (!port || port > MACHINE_POE_PORTS)
		return false;
	uint16_t mask = poe_gpio[port - 1];
	reg_read(RTL836X_REG_GPIO_67C_O_X0);
	uint16_t value = SFR_DATA_U16 & ~mask;
	if (enabled)
		value |= mask;
	REG_SET(RTL836X_REG_GPIO_67C_O_X0, value);
	return true;
}

uint8_t poe_admin_mask(void) __banked
{
	reg_read(RTL836X_REG_GPIO_67C_O_X0);
	uint16_t value = SFR_DATA_U16;
	uint8_t enabled = 0;
	for (uint8_t port = 0; port < MACHINE_POE_PORTS; port++)
		if (value & poe_gpio[port])
			enabled |= 1 << port;
	return enabled;
}
