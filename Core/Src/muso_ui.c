/*
 * muso_ui.c
 *
 *  Created on: 26 févr. 2026
 *      Author: f1ac0
 */

#include "muso_ui.h"
#include "main.h"
#include "is32fl3236.h"
#include "hiddevice.h"
#include "tusb.h"
#include <stdlib.h>


typedef struct {
	I2C_HandleTypeDef* bus;		//i2c bus to use
	uint8_t address;			//i2c address
	uint8_t enabled;
	uint8_t btn_seq[3];
	uint8_t btn_buf[6];
	uint8_t btn_change;
	uint8_t btn_change_req;
} touch_registers;

typedef struct {
	is32fl3237_registers ring;
	is32fl3237_registers buttons;
	touch_registers touch;
	uint8_t mode;
	uint8_t step;
	uint8_t volume;
} muso_ui;

muso_ui ui;



void muso_touch_init(touch_registers* touch, I2C_HandleTypeDef* bus, uint8_t address){
	touch->bus = bus;
	touch->address = address;
	touch->enabled = 0;
	touch->btn_seq[0]=0x01;
	touch->btn_seq[1]=0x10;
	touch->btn_seq[2]=0x17;
	touch->btn_buf[0]= touch->btn_buf[1]= touch->btn_buf[2]= touch->btn_buf[3]= touch->btn_buf[4]= touch->btn_buf[5]= 0x00;
	touch->btn_change=0;
	touch->btn_change_req=0;
}


uint8_t muso_touch_req(touch_registers* touch){
	/*2.294946041666666,I2C,Setup Write to [0x14] + ACK
	2.295016375000000,I2C,0x01 + ACK
	2.295078625000000,I2C,0x10 + ACK
	2.295140875000000,I2C,0x17 + ACK*/
	//uint8_t seq[3]={0x01,0x10,0x17};
	if(touch->enabled && HAL_I2C_GetState(touch->bus)==HAL_I2C_STATE_READY)
		if (HAL_I2C_Master_Seq_Transmit_IT(touch->bus, touch->address, touch->btn_seq, sizeof(touch->btn_seq),I2C_FIRST_FRAME) == HAL_OK) {
			touch->btn_change_req=1;
		}
		//note : the subsequent receive step of the sequence is done inside muso_touch_i2ctxcplt()
	return 0;
}


void muso_touch_btn_lightbtns(uint8_t brightness){
	if(ui.buttons.pwm[22]<brightness) ui.buttons.pwm[22]=brightness;//MORE4
	if(ui.buttons.pwm[13]<brightness) ui.buttons.pwm[13]=brightness;//MORE5
	if(ui.buttons.pwm[28]<brightness) ui.buttons.pwm[28]=brightness;//PREV
	if(ui.buttons.pwm[14]<brightness) ui.buttons.pwm[14]=brightness;//NEXT
	if(ui.buttons.pwm[5]<brightness) ui.buttons.pwm[5]=brightness;//FAV
	if(ui.buttons.pwm[18]<brightness) ui.buttons.pwm[18]=brightness;//MORE
	if(ui.buttons.pwm[15]<brightness) ui.buttons.pwm[15]=brightness;//PLAY
	if(ui.buttons.pwm[9]<brightness) ui.buttons.pwm[9]=brightness;//PROXIMITY (detect only mid range) on ICON1
	if(ui.buttons.pwm[16]<brightness) ui.buttons.pwm[16]=brightness;//PROXIMITY (detect also close range) on ICON4

	if(ui.buttons.pwm[34]<brightness) ui.buttons.pwm[34]=brightness;//FAV1
	if(ui.buttons.pwm[0]<brightness) ui.buttons.pwm[0]=brightness;//FAV2
	if(ui.buttons.pwm[2]<brightness) ui.buttons.pwm[2]=brightness;//FAV3
	if(ui.buttons.pwm[4]<brightness) ui.buttons.pwm[4]=brightness;//FAV4
	if(ui.buttons.pwm[7]<brightness) ui.buttons.pwm[7]=brightness;//FAV5
	if(ui.buttons.pwm[31]<brightness) ui.buttons.pwm[31]=brightness;//MORE1
	if(ui.buttons.pwm[29]<brightness) ui.buttons.pwm[29]=brightness;//MORE2
	if(ui.buttons.pwm[26]<brightness) ui.buttons.pwm[26]=brightness;//MORE3
}


void HAL_I2C_MasterRxCpltCallback(I2C_HandleTypeDef *hi2c){
	//parse data
	if(ui.touch.btn_buf[0]==0x01 && ui.touch.btn_buf[5]==0x17){ // data valid
		if(ui.touch.btn_buf[1]&0b00000001) ui.buttons.pwm[22]=32;//MORE4
		if(ui.touch.btn_buf[1]&0b00000010) ui.buttons.pwm[13]=32;//MORE5
		if(ui.touch.btn_buf[1]&0b00000100) ui.buttons.pwm[28]=32;//PREV
		//hid_key_press(HID_USAGE_CONSUMER_SCAN_PREVIOUS_TRACK, ui.touch.btn_buf[1]&0b00000100);
		hid_key_press(KEY_MEDIA_PREVIOUSSONG, ui.touch.btn_buf[1]&0b00000100);
		if(ui.touch.btn_buf[1]&0b00001000) ui.buttons.pwm[14]=32;//NEXT
		//hid_key_press(HID_USAGE_CONSUMER_SCAN_NEXT_TRACK, ui.touch.btn_buf[1]&0b00001000);
		hid_key_press(KEY_MEDIA_NEXTSONG, ui.touch.btn_buf[1]&0b00001000);
		if(ui.touch.btn_buf[1]&0b00010000) ui.buttons.pwm[5]=32;//FAV
		if(ui.touch.btn_buf[1]&0b00100000) ui.buttons.pwm[18]=32;//MORE
		if(ui.touch.btn_buf[1]&0b01000000) ui.buttons.pwm[15]=32;//PLAY
		//hid_key_press(HID_USAGE_CONSUMER_PLAY_PAUSE, ui.touch.btn_buf[1]&0b01000000);
		hid_key_press(KEY_MEDIA_PLAYPAUSE, ui.touch.btn_buf[1]&0b01000000);
		if(ui.touch.btn_buf[1]&0b10000000) ui.buttons.pwm[9]=32;//PROXIMITY (detect only mid range) on ICON1

		if(ui.touch.btn_buf[2]&0b00000001) ui.buttons.pwm[34]=32;//FAV1
		if(ui.touch.btn_buf[2]&0b00000010) ui.buttons.pwm[0]=32;//FAV2
		if(ui.touch.btn_buf[2]&0b00000100) ui.buttons.pwm[2]=32;//FAV3
		if(ui.touch.btn_buf[2]&0b00001000) ui.buttons.pwm[4]=32;//FAV4
		if(ui.touch.btn_buf[2]&0b00010000) ui.buttons.pwm[7]=32;//FAV5
		if(ui.touch.btn_buf[2]&0b00100000) ui.buttons.pwm[31]=32;//MORE1
		if(ui.touch.btn_buf[2]&0b01000000) ui.buttons.pwm[29]=32;//MORE2
		if(ui.touch.btn_buf[2]&0b10000000) ui.buttons.pwm[26]=32;//MORE3

		if(ui.touch.btn_buf[3]&0b10000000) ui.buttons.pwm[16]=32;//PROXIMITY (detect also close range) on ICON4

		if(ui.touch.btn_buf[1]&0b10000000) muso_touch_btn_lightbtns(20); //if proximity we show all buttons

		/*
		if(ui.touch.btn_buf[3]&0b00000001) ui.buttons.pwm[22]=32;//MORE4
		if(ui.touch.btn_buf[3]&0b00000010) ui.buttons.pwm[13]=32;//MORE5
		if(ui.touch.btn_buf[3]&0b00000100) ui.buttons.pwm[28]=32;//PREV
		if(ui.touch.btn_buf[3]&0b00001000) ui.buttons.pwm[14]=32;//NEXT
		if(ui.touch.btn_buf[3]&0b00010000) ui.buttons.pwm[5]=32;//FAV
		if(ui.touch.btn_buf[3]&0b00100000) ui.buttons.pwm[18]=32;//MORE
		if(ui.touch.btn_buf[3]&0b01000000) ui.buttons.pwm[15]=32;//PLAY
		if(ui.touch.btn_buf[3]&0b10000000) ui.buttons.pwm[16]=32;//PROXIMITY
		if(ui.touch.btn_buf[4]&0b00000001) ui.buttons.pwm[3]=32;//VOL1
		if(ui.touch.btn_buf[4]&0b00000010) ui.buttons.pwm[6]=32;//VOL2
		if(ui.touch.btn_buf[4]&0b00000100) ui.buttons.pwm[8]=32;//VOL3
		if(ui.touch.btn_buf[4]&0b00001000) ui.buttons.pwm[11]=32;//VOL4
		if(ui.touch.btn_buf[4]&0b00010000) ui.buttons.pwm[20]=32;//VOL5
		if(ui.touch.btn_buf[4]&0b00100000) ui.buttons.pwm[24]=32;//VOL6
		if(ui.touch.btn_buf[4]&0b01000000) ui.buttons.pwm[27]=32;//VOL7
		if(ui.touch.btn_buf[4]&0b10000000) ui.buttons.pwm[30]=32;//VOL8
		 */
	}
	ui.touch.btn_change=0;
}

uint8_t muso_touch_btn_dis(touch_registers* touch, uint8_t btna, uint8_t btnb){
	/*7.457886333333334,I2C,Setup Write to [0x14] + ACK
	7.457983833333333,I2C,0x01 + ACK
	7.458046083333334,I2C,0x17 + ACK
	7.458108291666667,I2C,0x01 + ACK
	7.458170541666667,I2C,0x00 + ACK
	7.458232791666667,I2C,0xFF + ACK
	7.458295000000000,I2C,0xFF + ACK
	7.458357208333333,I2C,0xFF + ACK
	7.458419416666667,I2C,0xFF + ACK
	7.458481625000000,I2C,0xFF + ACK
	7.458543833333334,I2C,0xFF + ACK
	7.458606041666667,I2C,0xFF + ACK
	7.458668291666666,I2C,0xFF + ACK
	7.458730500000000,I2C,0x17 + ACK*/
	uint8_t seq[11]={btna, btnb, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x17};
	if (HAL_I2C_Mem_Write(touch->bus, touch->address, 0x0117, I2C_MEMADD_SIZE_16BIT, seq, sizeof(seq), 10000) != HAL_OK) { //ring shutdown
		return 1;
	}
	HAL_Delay(1);
	return 0;
}

uint8_t muso_touch_btn_cfg(touch_registers* touch, uint8_t btna, uint8_t btnb, uint8_t cfg3, uint8_t cfg7){
	/*7.444314375000000,I2C,Setup Write to [0x14] + ACK
	7.444412000000000,I2C,0x01 + ACK
	7.444474250000000,I2C,0x17 + ACK
	7.444536458333333,I2C,0x00 + ACK
	7.444598708333333,I2C,0x01 + ACK
	7.444660958333333,I2C,0x00 + ACK
	7.444723208333333,I2C,0x00 + ACK
	7.444785458333333,I2C,0x00 + ACK
	7.444847708333334,I2C,0x01 + ACK
	7.444909958333334,I2C,0x00 + ACK
	7.444972208333334,I2C,0x00 + ACK
	7.445034458333334,I2C,0x00 + ACK
	7.445096708333334,I2C,0x7D + ACK
	7.445158958333334,I2C,0x17 + ACK*/
	uint8_t seq[11]={btna, btnb, 0x00, 0x00, 0x00, cfg3, 0x00, 0x00, 0x00, cfg7, 0x17};
	if (HAL_I2C_Mem_Write(touch->bus, touch->address, 0x0117, I2C_MEMADD_SIZE_16BIT, seq, sizeof(seq), 10000) != HAL_OK) { //ring shutdown
		return 1;
	}
	HAL_Delay(1);
	return 0;
}

uint8_t muso_touch_prox_en(touch_registers* touch){
	/*7.486798250000000,I2C,Setup Write to [0x14] + ACK
	7.486868541666666,I2C,0x01 + ACK
	7.486930791666667,I2C,0x16 + ACK
	7.486993041666667,I2C,0x00 + ACK
	7.487055291666667,I2C,0x00 + ACK
	7.487117541666667,I2C,0x00 + ACK
	7.487179791666667,I2C,0x00 + ACK
	7.487242041666667,I2C,0x00 + ACK
	7.487304291666667,I2C,0x17 + ACK*/
	//The fist time the 1st bit is 0, the second time it it 1, it is probably enabling something like the proximity sensor
	uint8_t seq[6]={0x01, 0x00, 0x00, 0x00, 0x00, 0x17};
	if (HAL_I2C_Mem_Write(touch->bus, touch->address, 0x0116, I2C_MEMADD_SIZE_16BIT, seq, sizeof(seq), 10000) != HAL_OK) { //ring shutdown
		return 1;
	}
	return 0;
}

uint8_t muso_touch_prox_dis(touch_registers* touch){
	/*7.486798250000000,I2C,Setup Write to [0x14] + ACK
	7.486868541666666,I2C,0x01 + ACK
	7.486930791666667,I2C,0x16 + ACK
	7.486993041666667,I2C,0x00 + ACK
	7.487055291666667,I2C,0x00 + ACK
	7.487117541666667,I2C,0x00 + ACK
	7.487179791666667,I2C,0x00 + ACK
	7.487242041666667,I2C,0x00 + ACK
	7.487304291666667,I2C,0x17 + ACK*/
	//The fist time the 1st bit is 0, the second time it it 1, it is probably enabling something like the proximity sensor
	uint8_t seq[6]={0x00, 0x00, 0x00, 0x00, 0x00, 0x17};
	if (HAL_I2C_Mem_Write(touch->bus, touch->address, 0x0116, I2C_MEMADD_SIZE_16BIT, seq, sizeof(seq), 10000) != HAL_OK) { //ring shutdown
		return 1;
	}
	return 0;
}

uint8_t muso_touch_start(touch_registers* touch){
	HAL_Delay(1);//after lifting the reset pin, let the conrtoller boot
	/*	6.682853416666667,I2C,Setup Read to [0x14] + ACK
		6.682924208333334,I2C,0xFF + NAK*/
	//start with polling because it takes some delay to start
	uint8_t t=5;
	uint8_t r=0;
	do{
		HAL_I2C_Master_Receive(touch->bus, touch->address, &r ,1 , 10000);
		if(r==0xff){
			break;
		}else{
			if(t--==0) return 10;
			HAL_Delay(1000);
		}
	}while(1);
	HAL_Delay(1);
/*	6.683185333333333,I2C,Setup Write to [0x14] + ACK
	6.683257375000000,I2C,0x01 + ACK
	6.683319666666667,I2C,0x38 + ACK
	6.683381916666667,I2C,0x00 + ACK
	6.683444166666667,I2C,0x00 + ACK
	6.683506416666667,I2C,0xC7 + ACK
	6.683568625000000,I2C,0xFF + ACK
	6.683630833333333,I2C,0x17 + ACK*/
	uint8_t seq_a[5]={0x00, 0x00, 0xc7, 0xff, 0x17};
	if (HAL_I2C_Mem_Write(touch->bus, touch->address, 0x0138, I2C_MEMADD_SIZE_16BIT, seq_a, sizeof(seq_a), 10000) != HAL_OK) { //ring shutdown
		return 1;
	}
	HAL_Delay(12);
	/*6.702862625000000,I2C,Setup Read to [0x14] + ACK
	6.702934041666667,I2C,0x01 + ACK
	6.702996291666667,I2C,0x00 + ACK
	6.703058541666667,I2C,0x08 + ACK
	6.703120791666667,I2C,0x00 + ACK
	6.703183041666667,I2C,0xA9 + ACK
	6.703245291666667,I2C,0x11 + ACK
	6.703307541666667,I2C,0x0B + ACK
	6.703369750000000,I2C,0x19 + ACK
	6.703432000000000,I2C,0x00 + ACK
	6.703494250000000,I2C,0x3C + ACK
	6.703556500000000,I2C,0x01 + ACK
	6.703618750000000,I2C,0x01 + ACK
	6.703680958333333,I2C,0xDB + ACK
	6.703743208333333,I2C,0xFE + ACK
	6.703805416666667,I2C,0x17 + NAK*/
	//uint8_t seq_z[16]={0x15, 0x01, 0x00, 0x08, 0x00, 0xa9, 0x11, 0x0b, 0x19, 0x00, 0x3c, 0x01, 0x01, 0xdb, 0xfe, 0x17};
	//HAL_I2C_Slave_Transmit(touch->bus, seq_z, sizeof(seq_z), 10000);
	//HAL_Delay(200);
	uint8_t seq_z[15];//={0x15, 0x01, 0x00, 0x08, 0x00, 0xa9, 0x11, 0x0b, 0x19, 0x00, 0x3c, 0x01, 0x01};
	if (HAL_I2C_Master_Receive(touch->bus, touch->address, seq_z, sizeof(seq_z), 10000) != HAL_OK) { //ring shutdown
		return 1;
	}
	HAL_Delay(300);
	/*7.003974166666667,I2C,Setup Write to [0x14] + ACK
	7.004046208333333,I2C,0x01 + ACK
	7.004108458333334,I2C,0x3C + ACK
	7.004170666666667,I2C,0x01 + ACK
	7.004232916666667,I2C,0x00 + ACK
	7.004295166666667,I2C,0x00 + ACK
	7.004357416666666,I2C,0xC2 + ACK
	7.004419666666666,I2C,0xFF + ACK
	7.004481875000000,I2C,0x17 + ACK*/
	uint8_t seq_b[6]={0x01, 0x00, 0x00, 0xc2, 0xff, 0x17};
	if (HAL_I2C_Mem_Write(touch->bus, touch->address, 0x013c, I2C_MEMADD_SIZE_16BIT, seq_b, sizeof(seq_b), 10000) != HAL_OK) { //ring shutdown
		return 1;
	}
	HAL_Delay(50);
	/*7.053982708333334,I2C,Setup Read to [0x14] + ACK
	7.054054125000000,I2C,0x01 + ACK
	7.054116375000000,I2C,0x00 + ACK
	7.054178625000000,I2C,0x38 + ACK
	7.054240833333333,I2C,0x00 + ACK
	7.054303083333333,I2C,0xB5 + ACK
	7.054365333333333,I2C,0x11 + ACK
	7.054427583333333,I2C,0x15 + ACK
	7.054489833333333,I2C,0x00 + ACK
	7.054552083333333,I2C,0x00 + ACK
	7.054614333333333,I2C,0x29 + ACK
	7.054676583333333,I2C,0x00 + ACK
	7.054738833333333,I2C,0x00 + ACK
	7.054801083333333,I2C,0x00 + ACK
	7.054863333333333,I2C,0x80 + ACK
	7.054925583333334,I2C,0x4C + ACK
	7.054987833333334,I2C,0x00 + ACK
	7.055050083333334,I2C,0x00 + ACK
	7.055112333333334,I2C,0x00 + ACK
	7.055174583333334,I2C,0x00 + ACK
	7.055236833333334,I2C,0x00 + ACK
	7.055299083333334,I2C,0x00 + ACK
	7.055361333333333,I2C,0x00 + ACK
	7.055423583333333,I2C,0x04 + ACK
	7.055485833333333,I2C,0x00 + ACK
	7.055548083333333,I2C,0x08 + ACK
	7.055610333333333,I2C,0x00 + ACK
	7.055672583333333,I2C,0x0C + ACK
	7.055734791666667,I2C,0x00 + ACK
	7.055797041666667,I2C,0x00 + ACK
	7.055859291666667,I2C,0x00 + ACK
	7.055921541666667,I2C,0x00 + ACK
	7.055983833333333,I2C,0x00 + ACK
	7.056046041666667,I2C,0x00 + ACK
	7.056108291666667,I2C,0x00 + ACK
	7.056170541666667,I2C,0x00 + ACK
	7.056232791666667,I2C,0x00 + ACK
	7.056295041666667,I2C,0xDC + ACK
	7.056357291666667,I2C,0x05 + ACK
	7.056419500000000,I2C,0x00 + ACK
	7.056481750000000,I2C,0x00 + ACK
	7.056544000000000,I2C,0x00 + ACK
	7.056606250000000,I2C,0x00 + ACK
	7.056668500000000,I2C,0x00 + ACK
	7.056730750000000,I2C,0x00 + ACK
	7.056793000000000,I2C,0x00 + ACK
	7.056855250000000,I2C,0x00 + ACK
	7.056917500000000,I2C,0x00 + ACK
	7.056979750000000,I2C,0x00 + ACK
	7.057042000000000,I2C,0x00 + ACK
	7.057104250000000,I2C,0x00 + ACK
	7.057166500000000,I2C,0x00 + ACK
	7.057228750000000,I2C,0x00 + ACK
	7.057291000000000,I2C,0x00 + ACK
	7.057353250000000,I2C,0x00 + ACK
	7.057415500000000,I2C,0x00 + ACK
	7.057477750000000,I2C,0x00 + ACK
	7.057540000000000,I2C,0x00 + ACK
	7.057602250000000,I2C,0x00 + ACK
	7.057664500000000,I2C,0x00 + ACK
	7.057726750000000,I2C,0x00 + ACK
	7.057789000000000,I2C,0xFE + ACK
	7.057851208333333,I2C,0xFC + ACK
	7.057913416666667,I2C,0x17 + NAK*/
	uint8_t seq_y[63];//={0x15, 0x01, 0x00, 0x08, 0x00, 0xa9, 0x11, 0x0b, 0x19, 0x00, 0x3c, 0x01, 0x01};
	if (HAL_I2C_Master_Receive(touch->bus, touch->address, seq_y, sizeof(seq_y), 10000) != HAL_OK) { //ring shutdown
		return 1;
	}
	HAL_Delay(1);

	/*7.058085833333333,I2C,Setup Write to [0x14] + ACK
	7.058157916666667,I2C,0x01 + ACK
	7.058220166666667,I2C,0x3B + ACK
	7.058282416666667,I2C,0x00 + ACK
	7.058344666666667,I2C,0x00 + ACK
	7.058406916666667,I2C,0xC4 + ACK
	7.058469166666667,I2C,0xFF + ACK
	7.058531375000000,I2C,0x17 + ACK*/
	uint8_t seq_c[5]={0x00, 0x00, 0xc4, 0xff, 0x17};
	if (HAL_I2C_Mem_Write(touch->bus, touch->address, 0x013b, I2C_MEMADD_SIZE_16BIT, seq_c, sizeof(seq_c), 10000) != HAL_OK) { //ring shutdown
		return 1;
	}
	HAL_Delay(400);


	muso_touch_btn_cfg(touch,0x00,0x00,0x01,0x7d);
	muso_touch_btn_cfg(touch,0x00,0x01,0x01,0x7d);
	muso_touch_btn_cfg(touch,0x00,0x02,0x01,0x7d);
	muso_touch_btn_cfg(touch,0x00,0x03,0x01,0x7d);
	muso_touch_btn_cfg(touch,0x00,0x04,0x01,0x64);
	muso_touch_btn_cfg(touch,0x00,0x05,0x01,0x7d);
	muso_touch_btn_cfg(touch,0x00,0x06,0x01,0x7d);
	muso_touch_btn_cfg(touch,0x00,0x07,0x01,0x7d);
	muso_touch_btn_cfg(touch,0x00,0x08,0x01,0x7d);
	muso_touch_btn_cfg(touch,0x00,0x09,0x01,0x64);
	HAL_Delay(1);
	muso_touch_btn_cfg(touch,0x00,0x0a,0x01,0x7d);
	muso_touch_btn_cfg(touch,0x00,0x0b,0x01,0x7d);
	muso_touch_btn_cfg(touch,0x00,0x0c,0x01,0x7d);
	muso_touch_btn_cfg(touch,0x00,0x0d,0x01,0x7d);
	muso_touch_btn_cfg(touch,0x00,0x0e,0x01,0x7d);
	muso_touch_btn_cfg(touch,0x00,0x0f,0x05,0x23);
	HAL_Delay(2);
	muso_touch_btn_dis(touch,0x01,0x00);
	muso_touch_btn_dis(touch,0x01,0x01);
	muso_touch_btn_dis(touch,0x01,0x02);
	muso_touch_btn_dis(touch,0x01,0x03);
	muso_touch_btn_dis(touch,0x01,0x04);
	muso_touch_btn_dis(touch,0x01,0x05);
	muso_touch_btn_dis(touch,0x01,0x06);
	muso_touch_btn_dis(touch,0x01,0x07);
	muso_touch_btn_dis(touch,0x01,0x08);
	muso_touch_btn_dis(touch,0x01,0x09);
	muso_touch_btn_dis(touch,0x01,0x0a);
	muso_touch_btn_dis(touch,0x01,0x0b);
	muso_touch_btn_dis(touch,0x01,0x0c);
	muso_touch_btn_dis(touch,0x01,0x0d);
	muso_touch_btn_dis(touch,0x01,0x0e);
	muso_touch_btn_cfg(touch,0x01,0x0f,0x06,0x0f);
	HAL_Delay(2);
	muso_touch_btn_dis(touch,0x02,0x00);
	muso_touch_btn_dis(touch,0x02,0x01);
	muso_touch_btn_dis(touch,0x02,0x02);
	muso_touch_btn_dis(touch,0x02,0x03);
	muso_touch_btn_dis(touch,0x02,0x04);
	muso_touch_btn_dis(touch,0x02,0x05);
	muso_touch_btn_dis(touch,0x02,0x06);
	muso_touch_btn_dis(touch,0x02,0x07);
	muso_touch_btn_dis(touch,0x02,0x08);
	muso_touch_btn_dis(touch,0x02,0x09);
	muso_touch_btn_dis(touch,0x02,0x0a);
	muso_touch_btn_dis(touch,0x02,0x0b);
	muso_touch_btn_dis(touch,0x02,0x0c);
	muso_touch_btn_dis(touch,0x02,0x0d);
	muso_touch_btn_dis(touch,0x02,0x0e);
	muso_touch_btn_cfg(touch,0x02,0x0f,0x0a,0x14);
	HAL_Delay(2);

	muso_touch_prox_dis(touch);

	touch->enabled = 1;
	return 0;
}


void muso_ui_init(I2C_HandleTypeDef* bus){
	ui.mode=0;
	ui.volume=0;

	HAL_GPIO_WritePin(TOUCH_RESET_GPIO_Port, TOUCH_RESET_Pin, GPIO_PIN_SET); //need to be active before setting up the touch uc
	muso_touch_init(&ui.touch, bus, 0x14);
	muso_touch_start(&ui.touch);

	HAL_GPIO_WritePin(LEDS_EN_GPIO_Port, LEDS_EN_Pin, GPIO_PIN_SET); //need to be active before updating the registers
	is32fl3237_init(&ui.ring, bus, 0x6A); //b01101010); //0b01111010 for 3236
	is32fl3237_init(&ui.buttons, bus, 0x6E); //0b01101110);

	HAL_GPIO_WritePin(VOLUME_ENCODER_EN_GPIO_Port, VOLUME_ENCODER_EN_Pin, GPIO_PIN_SET); //need to be active to sense the volume rotation

	for(uint8_t l=0; l<36; l++) {
		ui.ring.led_scaling[l] = 255; //LED on, max
		ui.ring.pwm[l] = 32; //((uint16_t)l)*255/35;
		ui.buttons.led_scaling[l] = (l==12 || l==19 || l==21 || l==23|| l==25)?0:255; //exclude missing lines
		ui.buttons.pwm[l] = (l==12 || l==19 || l==21 || l==23|| l==25)?0:32;
	}
	is32fl3237_start(&ui.ring);
	is32fl3237_start(&ui.buttons);

}


//// Ring LED patterns
uint8_t volleds[12]={3,6,8,11,20,24,27,30,32,33,35,1};

void muso_mode_next(){
	//debounce; not used with encoder
	//static uint32_t tick = 0;
	//uint32_t newtick = HAL_GetTick();
	//if(newtick-tick>300){
	//	ui.mode = (ui.mode+1)%14;
	//	tick = newtick;
	//}
	ui.mode = (ui.mode+1)%14;
	ui.volume = (ui.volume+1)%12;

	ui.buttons.pwm[volleds[ui.volume]]=10;

//	hid_key_press(HID_USAGE_CONSUMER_VOLUME_INCREMENT, 1);
	hid_key_press(KEY_MEDIA_VOLUMEUP, 1);
}

void muso_mode_prev(){
	//static uint32_t tick = 0;
	//uint32_t newtick = HAL_GetTick();
	//if(newtick-tick>300){
	//	ui.mode = (ui.mode+13)%14; //-1
	//	tick = newtick;
	//}
	ui.mode = (ui.mode+13)%14; //-1
	ui.volume = (ui.volume+11)%12;

	ui.buttons.pwm[volleds[ui.volume]]=10;

	//hid_key_press(HID_USAGE_CONSUMER_VOLUME_DECREMENT, 1);
	hid_key_press(KEY_MEDIA_VOLUMEDOWN, 1);
}


void muso_update_ring(){
	static uint8_t oldmode = 0;

	switch(ui.mode){
		case 0: //rotating incremental brightness
			ui.step=(ui.step+1)%36;
			for(uint8_t l=0; l<36; l++) {
				ui.ring.pwm[l] = ((uint16_t)(l+ui.step)%36)*64/35;
			}
			is32fl3237_update_pwm(&ui.ring);
			break;
		case 1: //rotating dot
			ui.step=(ui.step+1)%36;
			for(uint8_t l=0; l<36; l++) {
				ui.ring.pwm[l] = (l==ui.step)?64:3; //64-(uint16_t)((l+step)%36 + (35-l+35-step)%36)*64/35;
			}
			is32fl3237_update_pwm(&ui.ring);
			break;
		case 2: //rotating shadow
			ui.step=(ui.step+1)%36;
			for(uint8_t l=0; l<36; l++) {
				ui.ring.pwm[l] = 128-(((uint16_t)((l+35-ui.step)%36))*128/35);
			}
			is32fl3237_update_pwm(&ui.ring);
			break;
		case 3: //sort of clock (but 36 seconds per 'minute')
			static uint8_t div=0;
			static uint8_t h=0;
			div=(div+1)%25;
			if(div==0){
				ui.step=(ui.step+1)%36;
				if(ui.step==0)
					h=(h+1)%36;
				for(uint8_t l=0; l<36; l++) {
					ui.ring.pwm[l] = (l==h)?64:((l==ui.step)?32:3);
				}
				is32fl3237_update_pwm(&ui.ring);
			}
			break;
		case 4: //one fading dot
			ui.step=(ui.step+1)%36;
			for(uint8_t l=0; l<36; l++)
				ui.ring.pwm[l] = (l==ui.step)?128:(ui.ring.pwm[l]/2);
			is32fl3237_update_pwm(&ui.ring);
			break;
		case 5: //2 opposing fading dots
			ui.step=(ui.step+1)%36;
			for(uint8_t l=0; l<36; l++)
				ui.ring.pwm[l] = (l==ui.step || l==(35-ui.step))?128:(ui.ring.pwm[l]/2);
			is32fl3237_update_pwm(&ui.ring);
			break;
		case 6: //3 fading dots cw
			ui.step=(ui.step+1)%36;
			for(uint8_t l=0; l<36; l++)
				ui.ring.pwm[l] = (l%12==ui.step%12)?128:(ui.ring.pwm[l]/2);
			is32fl3237_update_pwm(&ui.ring);
			break;
		case 7: //3 fading dots cw + 1 fading dot ccw
			ui.step=(ui.step+1)%36;
			for(uint8_t l=0; l<36; l++)
				ui.ring.pwm[l] = (l%12==ui.step%12 || l==(35-ui.step))?128:(ui.ring.pwm[l]/2);
			is32fl3237_update_pwm(&ui.ring);
			break;
		case 8: //binary counter
			static uint32_t count=0;
			count++;
			for(uint8_t l=0; l<36; l++)
				ui.ring.pwm[l] = ((1<<l) & count)?128:0;
			is32fl3237_update_pwm(&ui.ring);
			break;
		case 9: //random brightness
			if(oldmode!=ui.mode)
				for(uint8_t l=0; l<36; l++)
					ui.ring.pwm[l] = 32;
			else
				for(uint8_t l=0; l<36; l++) {
					int r=rand();
					if(r&0b100)
						ui.ring.pwm[l] = (ui.ring.pwm[l] + (r&0b011)) & 0b111111;
					else
						ui.ring.pwm[l] = (ui.ring.pwm[l] - (r&0b011)) & 0b111111;
				}
			is32fl3237_update_pwm(&ui.ring);
			break;
		case 10: //random spark
			uint8_t r = (uint8_t)rand();
			for(uint8_t l=0; l<36; l++)
				ui.ring.pwm[l] = (l==r)?(256-(r&0b11100000)):(ui.ring.pwm[l]/2);
			is32fl3237_update_pwm(&ui.ring);
			break;
		case 11: //random explosion
			{uint8_t p[36];
			for(uint8_t l=0; l<36; l++)
				p[l] = (ui.ring.pwm[(l==0)?35:(l-1)] + ui.ring.pwm[(l+1)%36]) /4;
			uint8_t r = (uint8_t)rand();
			for(uint8_t l=0; l<36; l++)
				ui.ring.pwm[l] = (l==r)?(256-(r&0b11100000)):p[l];
			is32fl3237_update_pwm(&ui.ring);
			}
			break;
		case 12: //random dilution
			{uint8_t p[36];
			for(uint8_t l=0; l<36; l++)
				p[l] = (ui.ring.pwm[(l==0)?35:(l-1)] + ui.ring.pwm[l] + ui.ring.pwm[(l+1)%36]) /4;
			uint8_t r = (uint8_t)rand();
			for(uint8_t l=0; l<36; l++)
				ui.ring.pwm[l] = (l==r)?(256-(r&0b11100000)):p[l];
			is32fl3237_update_pwm(&ui.ring);
			}
			break;
		case 13: //clock
			{
				//1 seconde = 50 frames
				//1 minute = 60 secondes = 3000 frames => 1 led seconde = 83.33 frame
				//1 heure = 60 minutes = 180000 frames => 1 led minute = 5000 frame
				//24 heures = 4320000 frames => 1 led heure = 120000 frame

				static uint32_t f=0;
				f=(f+1)%4320000;

				//intensity gradients between two consecutive leds for seconds, minutes and hours
				uint8_t rs = ((f*3)%250)/63; //0-4
				uint8_t rm = (f%5000)/715; //0-6
				uint8_t rh = (f%120000)/7059; //0-16

			for(uint8_t l=0; l<36; l++)
				ui.ring.pwm[l] = ((l==((f/120000)%36))?(16-rh):((l==(((f/120000)+1)%36))?rh:0)) +
								((l==((f/5000)%36))?(6-rm):((l==(((f/5000)+1)%36))?rm:0)) +
								((l==((f*3/250)%36))?(3-rs):((l==(((f*3/250)+1)%36))?rs:0));
/*			muso_ring.pwm[l] = (l==((f/120000)%36))?(16-rh):(
							(l==(((f/120000)+1)%36)?rh:(
							(l==((f/5000)%36))?(6-rm):(
							(l==(((f/5000)+1)%36))?rm:(
							(l==((f*3/250)%36))?(3-rs):(
							(l==((f*3/250)+1)%36)?rs:0
									))))));
*/
			is32fl3237_update_pwm(&ui.ring);
			}
			break;


	}
	oldmode=ui.mode;
}


void muso_update_ring_touch(){
	if(ui.touch.btn_buf[0]==0x01 && ui.touch.btn_buf[5]==0x17){
		ui.ring.pwm[0] = (ui.touch.btn_buf[1]&0b00000001)?36:0;
		ui.ring.pwm[1] = (ui.touch.btn_buf[1]&0b00000010)?36:0;
		ui.ring.pwm[2] = (ui.touch.btn_buf[1]&0b00000100)?36:0;
		ui.ring.pwm[3] = (ui.touch.btn_buf[1]&0b00001000)?36:0;
		ui.ring.pwm[4] = (ui.touch.btn_buf[1]&0b00010000)?36:0;
		ui.ring.pwm[5] = (ui.touch.btn_buf[1]&0b00100000)?36:0;
		ui.ring.pwm[6] = (ui.touch.btn_buf[1]&0b01000000)?36:0;
		ui.ring.pwm[7] = (ui.touch.btn_buf[1]&0b10000000)?36:0;
		ui.ring.pwm[8] = (ui.touch.btn_buf[2]&0b00000001)?36:0;
		ui.ring.pwm[9] = (ui.touch.btn_buf[2]&0b00000010)?36:0;
		ui.ring.pwm[10] = (ui.touch.btn_buf[2]&0b00000100)?36:0;
		ui.ring.pwm[11] = (ui.touch.btn_buf[2]&0b00001000)?36:0;
		ui.ring.pwm[12] = (ui.touch.btn_buf[2]&0b00010000)?36:0;
		ui.ring.pwm[13] = (ui.touch.btn_buf[2]&0b00100000)?36:0;
		ui.ring.pwm[14] = (ui.touch.btn_buf[2]&0b01000000)?36:0;
		ui.ring.pwm[15] = (ui.touch.btn_buf[2]&0b10000000)?36:0;
		ui.ring.pwm[16] = (ui.touch.btn_buf[3]&0b00000001)?36:0;
		ui.ring.pwm[17] = (ui.touch.btn_buf[3]&0b00000010)?36:0;
		ui.ring.pwm[18] = (ui.touch.btn_buf[3]&0b00000100)?36:0;
		ui.ring.pwm[19] = (ui.touch.btn_buf[3]&0b00001000)?36:0;
		ui.ring.pwm[20] = (ui.touch.btn_buf[3]&0b00010000)?36:0;
		ui.ring.pwm[21] = (ui.touch.btn_buf[3]&0b00100000)?36:0;
		ui.ring.pwm[22] = (ui.touch.btn_buf[3]&0b01000000)?36:0;
		ui.ring.pwm[23] = (ui.touch.btn_buf[3]&0b10000000)?36:0;
		ui.ring.pwm[24] = (ui.touch.btn_buf[4]&0b00000001)?36:0;
		ui.ring.pwm[25] = (ui.touch.btn_buf[4]&0b00000010)?36:0;
		ui.ring.pwm[26] = (ui.touch.btn_buf[4]&0b00000100)?36:0;
		ui.ring.pwm[27] = (ui.touch.btn_buf[4]&0b00001000)?36:0;
		ui.ring.pwm[28] = (ui.touch.btn_buf[4]&0b00010000)?36:0;
		ui.ring.pwm[29] = (ui.touch.btn_buf[4]&0b00100000)?36:0;
		ui.ring.pwm[30] = (ui.touch.btn_buf[4]&0b01000000)?36:0;
		ui.ring.pwm[31] = (ui.touch.btn_buf[4]&0b10000000)?36:0;
		ui.ring.pwm[32] = 36;
		ui.ring.pwm[33] = 36;
		ui.ring.pwm[34] = 36;
		ui.ring.pwm[35] = 36;
		is32fl3237_update_pwm(&ui.ring);
	}
}

////Touch LEDs
void muso_update_touch(){
	//fade all leds
	static uint8_t delay=0;
	if(delay++>3){
		for(uint8_t i=0;i<36;i++){
			if(ui.buttons.pwm[i]>0) ui.buttons.pwm[i]--;
		}
		//if(muso_buttons.pwm[15]==0) muso_buttons.pwm[15]=16; //PLAY pulsing
		is32fl3237_update_pwm(&ui.buttons);
		delay=0;
	}
}

void muso_update(){
	//update buttons. can't be done inside interrupt since i2c may be busy and we can't wait there
	if(ui.touch.btn_change==1)
		muso_touch_req(&ui.touch);

	muso_update_touch();
	muso_update_ring();
	//muso_update_ring_touch();
}

////Callbacks

void muso_touch_interrupt(){
	ui.touch.btn_change=1;
	ui.buttons.pwm[10]=8; //ICON2
}

void muso_touch_i2ctxcplt(){
	if(ui.touch.btn_change_req && ui.touch.enabled && HAL_I2C_GetState(ui.touch.bus)==HAL_I2C_STATE_READY)
		if(HAL_I2C_Master_Seq_Receive_IT(ui.touch.bus, ui.touch.address, ui.touch.btn_buf, 6,I2C_LAST_FRAME) == HAL_OK){
			ui.touch.btn_change_req=0;
		}
}

void muso_touch_i2cerror(){
	ui.buttons.pwm[17]=8; //ICON3
}
void muso_touch_i2cabort(){
	ui.buttons.pwm[16]=8; //ICON4
}
