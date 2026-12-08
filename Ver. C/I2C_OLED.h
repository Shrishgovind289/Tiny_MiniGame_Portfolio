/*
 * I2C_OLED.h
 *
 * Created: 12/1/2026 2:17:54 AM
 *  Author: shris
 */ 


#ifndef I2C_OLED_H_
#define I2C_OLED_H_

#include <stdint.h>

#define SDA PB0
#define SCL PB3

#define SDA_MASK (1 << SDA)
#define SCL_MASK (1 << SCL)

#define OLED_ADDR 0x3C

void I2C_Init(void);

void SDA_LOW();
void SDA_RELEASE();

void SCL_LOW();
void SCL_RELEASE();

uint8_t I2C_START();
void I2C_STOP();

uint8_t I2C_WRITE(uint8_t data);

uint8_t OLED_command(uint8_t command);
uint8_t OLED_Init();
uint8_t OLED_Clear(void);


#endif /* I2C_OLED_H_ */