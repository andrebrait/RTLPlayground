/*
 * RTL836x stand-ins for unported GPIO/I2C/SerDes modules.
 * Their CLI commands remain disabled; only common runtime hooks are here.
 */
#include <stdint.h>
#include <stdbool.h>
#include "rtl837x_common.h"
#include "rtl837x_pins.h"
#include "rtl837x_serdes.h"

#pragma codeseg BANK3
#pragma constseg BANK3

/* The board has no reset button and no SFP cages (reset_pin GPIO_NA, both SDS unused) */
void gpio_input_setup(uint8_t pin) __banked
{
	(void)pin;
}


void gpio_output_setup(uint8_t pin, __xdata bool initial_val) __banked
{
	(void)pin;
	(void)initial_val;
}


bool sfp_read_block(uint8_t slot, uint8_t reg, uint8_t len) __banked __reentrant
{
	(void)slot;
	(void)reg;
	(void)len;
	return false;
}


void sds_pcs_config(uint8_t sds, __xdata enum sds_modes interface, __xdata bool en_inband) __banked
{
	(void)sds;
	(void)interface;
	(void)en_inband;
}
