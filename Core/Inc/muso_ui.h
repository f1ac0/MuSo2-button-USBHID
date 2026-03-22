/**
  ******************************************************************************
  * @file    MUSO_UI.h
  * @brief   This file contains the headers to control the Mu-So2 UI assembly.
  ******************************************************************************
  *
  * CC-BY-NC-SA f1ac0 2025
  *
  ******************************************************************************
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MUSO_UI_H
#define __MUSO_UI_H

#ifdef __cplusplus
 extern "C" {
#endif

#include "stm32f1xx_hal.h"

void muso_ui_init(I2C_HandleTypeDef* bus);
void muso_task();
void muso_update();
void muso_mode_next();
void muso_mode_prev();
void muso_touch_interrupt();
void muso_touch_i2ctxcplt();
void muso_touch_i2cerror();
void muso_touch_i2cabort();

#ifdef __cplusplus
}
#endif

#endif /* __MUSO_UI_H */
