/**
  ******************************************************************************
  * @file    IS32FL3236.h
  * @brief   This file contains the headers to control the IS32FL3236 I2C LED driver.
  ******************************************************************************
  *
  * CC-BY-NC-SA f1ac0 2025
  *
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __IS32FL3236_H
#define __IS32FL3236_H

#ifdef __cplusplus
 extern "C" {
#endif

#include "stm32f1xx_hal.h"

typedef struct {
	I2C_HandleTypeDef* bus;		//i2c bus to use
	uint8_t address;			//i2c address
	uint8_t enabled;
	uint8_t shutdown;			//0: shutdown (default) ; 1: normal
	uint8_t pwm[36];			//0-255 luminous intensity
	uint8_t pwm_update;			//0: update pwm and led_control registers
	uint8_t led_control[36];	//bit 0: 0=LED off (default), 1=LED on ; bit 2-1: intensity control 00=I (default), 01=I/2 10=I/3 11=I/4
	uint8_t global_control;		//0: normal (default) ; 1: shutdown all leds
	uint8_t output_frequency;	//0: 3kHz (default) ; 1: 22kHz
	uint8_t reset;				//0: reset registers to default values
} is31fl3236_registers;

typedef struct {
	I2C_HandleTypeDef* bus;		//i2c bus to use
	uint8_t address;			//i2c address
	uint8_t enabled;
	uint8_t control;			//bit0: 0=shutdown (default), 1=normal ; bit 2-1: PWM resolution ; bit 6-4: OSC frequency
	uint16_t pwm[36];			//0-65535 luminous intensity depending on pwm resolution inside control ; little endian
	uint8_t pwm_update;			//0: update pwm and led_control registers
	uint8_t led_scaling[36];	//Iout=Imax*(global_current/256)*(led_scaling/256)
	uint8_t global_current;		//
	uint8_t phase;				//
	uint8_t open_short_detect;	//
	uint8_t open_short[5];		//
	uint8_t temperature;		//
	uint8_t spread_spectrum;	//
	uint8_t reset;				//0: reset registers to default values
} is32fl3237_registers;

void is31fl3236_init(is31fl3236_registers* is31fl3236, I2C_HandleTypeDef* bus, uint8_t address);
uint8_t is31fl3236_start(is31fl3236_registers* is31fl3236);
void is31fl3236_update_pwm(is31fl3236_registers* is31fl3236);
void is32fl3237_init(is32fl3237_registers* is32fl3237, I2C_HandleTypeDef* bus, uint8_t address);
uint8_t is32fl3237_start(is32fl3237_registers* is32fl3237);
void is32fl3237_update_pwm(is32fl3237_registers* is32fl3237);

#ifdef __cplusplus
}
#endif

#endif /* __IS32FL3236_H */
