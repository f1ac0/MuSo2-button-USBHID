/*
 * is32fl3236.c
 *
 *  Created on: Jan 18, 2025
 *      Author: f1ac0
 */

#include "is32fl3236.h"


void is31fl3236_init(is31fl3236_registers* is31fl3236, I2C_HandleTypeDef* bus, uint8_t address){
	is31fl3236->bus = bus;
	is31fl3236->address = address;
	is31fl3236->enabled = 0;
	is31fl3236->shutdown = 1;
	is31fl3236->pwm_update = 0;
	is31fl3236->global_control = 0;
	is31fl3236->output_frequency = 0;
	is31fl3236->reset = 0;
}

uint8_t is31fl3236_start(is31fl3236_registers* is31fl3236) {
	if (HAL_I2C_Mem_Write(is31fl3236->bus, is31fl3236->address, 0x00, I2C_MEMADD_SIZE_8BIT, &is31fl3236->shutdown, 1, 10000) != HAL_OK) { //ring shutdown
		return 1;
	}
	if (HAL_I2C_Mem_Write(is31fl3236->bus, is31fl3236->address, 0x26, I2C_MEMADD_SIZE_8BIT, is31fl3236->led_control, 36, 10000) != HAL_OK) { //ring led control
		return 2;
	}
	if (HAL_I2C_Mem_Write(is31fl3236->bus, is31fl3236->address, 0x25, I2C_MEMADD_SIZE_8BIT, &is31fl3236->pwm_update, 1, 10000) != HAL_OK) { //update
		return 3;
	}
	if (HAL_I2C_Mem_Write(is31fl3236->bus, is31fl3236->address, 0x01, I2C_MEMADD_SIZE_8BIT, is31fl3236->pwm, 36, 10000) != HAL_OK) { //pwm
		return 4;
	}
	if (HAL_I2C_Mem_Write(is31fl3236->bus, is31fl3236->address, 0x25, I2C_MEMADD_SIZE_8BIT, &is31fl3236->pwm_update, 1, 10000) != HAL_OK) { //update
		return 5;
	}
	is31fl3236->enabled = 1;
	return 0;
}

void is31fl3236_update_pwm(is31fl3236_registers* is31fl3236){
	if(is31fl3236->enabled && HAL_I2C_GetState(is31fl3236->bus)==HAL_I2C_STATE_READY)
		if (HAL_I2C_Mem_Write_IT(is31fl3236->bus, is31fl3236->address, 0x01, I2C_MEMADD_SIZE_8BIT, is31fl3236->pwm, 37) != HAL_OK) { //ring shutdown, pwm and update
			is31fl3236->enabled = 0;
		}

}


void is32fl3237_init(is32fl3237_registers* is32fl3237, I2C_HandleTypeDef* bus, uint8_t address){
	is32fl3237->bus = bus;
	is32fl3237->address = address;
	is32fl3237->enabled = 0;
	is32fl3237->control = 0b01100001; //62KHz, 8bit, enabled
	is32fl3237->pwm_update = 0;
	is32fl3237->global_current = 16; //1/16 of max intensity
	is32fl3237->phase = 0b10111111; //phase delay enable
	is32fl3237->open_short_detect = 0;
	is32fl3237->open_short[0] = is32fl3237->open_short[1] = is32fl3237->open_short[2] = is32fl3237->open_short[3] = is32fl3237->open_short[4] = 0;
	is32fl3237->temperature = 0;
	is32fl3237->spread_spectrum = 0;
	is32fl3237->reset = 0;
}

uint8_t is32fl3237_start(is32fl3237_registers* is32fl3237) {
	if (HAL_I2C_Mem_Write(is32fl3237->bus, is32fl3237->address, 0x00, I2C_MEMADD_SIZE_8BIT, &is32fl3237->control, 1, 10000) != HAL_OK) { //ring shutdown
		return 1;
	}
	if (HAL_I2C_Mem_Write(is32fl3237->bus, is32fl3237->address, 0x6e, I2C_MEMADD_SIZE_8BIT, &is32fl3237->global_current, 1, 10000) != HAL_OK) { //ring shutdown
		return 2;
	}
	if (HAL_I2C_Mem_Write(is32fl3237->bus, is32fl3237->address, 0x70, I2C_MEMADD_SIZE_8BIT, &is32fl3237->phase, 1, 10000) != HAL_OK) { //ring shutdown
		return 3;
	}
	if (HAL_I2C_Mem_Write(is32fl3237->bus, is32fl3237->address, 0x4a, I2C_MEMADD_SIZE_8BIT, is32fl3237->led_scaling, 36, 10000) != HAL_OK) { //ring led control
		return 4;
	}
	if (HAL_I2C_Mem_Write(is32fl3237->bus, is32fl3237->address, 0x01, I2C_MEMADD_SIZE_8BIT, (uint8_t*)is32fl3237->pwm, 36*2, 10000) != HAL_OK) { //pwm
		return 5;
	}
	if (HAL_I2C_Mem_Write(is32fl3237->bus, is32fl3237->address, 0x49, I2C_MEMADD_SIZE_8BIT, &is32fl3237->pwm_update, 1, 10000) != HAL_OK) { //update
		return 6;
	}
	is32fl3237->enabled = 1;
	return 0;
}

void is32fl3237_update_pwm(is32fl3237_registers* is32fl3237){
	if(is32fl3237->enabled && HAL_I2C_GetState(is32fl3237->bus)==HAL_I2C_STATE_READY)
		if (HAL_I2C_Mem_Write_IT(is32fl3237->bus, is32fl3237->address, 0x01, I2C_MEMADD_SIZE_8BIT, (uint8_t*)is32fl3237->pwm, 36*2+1) != HAL_OK) { //ring shutdown, pwm and update
			is32fl3237->enabled = 0;
		}

}



