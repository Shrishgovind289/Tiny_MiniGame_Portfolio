/*
 * I2C_OLED.c
 *
 * Created: 12/1/2026 2:15:42 AM
 *  Author: shris
 */ 

#include "I2C_OLED.h"

#include <avr/io.h>
#define F_CPU 1000000UL
#include <avr/pgmspace.h>
#include <util/delay.h>
#include <stdint.h>

void I2C_Init() 
{
	// Disable internal pull-ups, release both lines
	PORTB &= ~(SDA_MASK | SCL_MASK);
	DDRB &= ~(SDA_MASK | SCL_MASK);
}

void SDA_LOW() //0
{
	PORTB &= ~SDA_MASK;
	DDRB |= SDA_MASK;
}

void SDA_RELEASE() //1
{
	DDRB &= ~SDA_MASK;
}

void SCL_LOW() //0
{
	PORTB &= ~SCL_MASK;
	DDRB |= SCL_MASK;
}

void SCL_RELEASE() //1
{
	DDRB &= ~SCL_MASK;
}

uint8_t I2C_START()
{
	SDA_RELEASE();
	SCL_RELEASE();
	_delay_us(5);

	if ((PINB & (SDA_MASK | SCL_MASK)) != (SDA_MASK | SCL_MASK)) 
	{
		return 0;
	}

	SDA_LOW();
	_delay_us(5);

	SCL_LOW();
	_delay_us(5);

	return 1;
}

void I2C_STOP(void)
{
	SDA_LOW();
	_delay_us(5);

	SCL_RELEASE();
	_delay_us(5);

	SDA_RELEASE();
	_delay_us(5);
}

uint8_t I2C_WRITE(uint8_t data)
{
	for (uint8_t i = 0; i < 8; i++) 
	{
		if (data & 0x80) 
		{
			SDA_RELEASE();
		} 
		else 
		{
			SDA_LOW();
		}

		_delay_us(5);
		SCL_RELEASE();
		_delay_us(5);

		SCL_LOW();
		_delay_us(5);

		data <<= 1;
	}

	// Ninth clock: receiver provides ACK
	SDA_RELEASE();
	_delay_us(5);

	SCL_RELEASE();
	_delay_us(5);

	uint8_t ack = !(PINB & SDA_MASK);

	SCL_LOW();
	_delay_us(5);

	return ack;
}

uint8_t OLED_command(uint8_t command)
{
	if (!I2C_START()) 
	{
		return 0;
	}

	uint8_t ok = I2C_WRITE(OLED_ADDR << 1) && I2C_WRITE(0x00) && I2C_WRITE(command);

	I2C_STOP();
	return ok;
}

uint8_t OLED_Init()
{
	static const uint8_t init_seq[] PROGMEM = {
		0xAE,       // Display OFF
		0xD5, 0x80, // Clock
		0xA8, 0x3F, // 64 rows
		0xD3, 0x00, // Display offset
		0x40,       // Start line
		0x8D, 0x14, // Charge pump ON
		0x20, 0x00, // Horizontal addressing
		0xA1,       // Segment remap
		0xC8,       // COM scan direction
		0xDA, 0x12, // COM configuration
		0x81, 0x7F, // Contrast
		0xD9, 0xF1, // Precharge
		0xDB, 0x40, // VCOMH
		0xA4,       // Use display RAM
		0xA6,       // Normal display
		0x2E,       // Disable scrolling
		0xAF        // Display ON
	};

	for (uint8_t i = 0; i < sizeof(init_seq); i++) 
	{
		if (!OLED_command(pgm_read_byte(&init_seq[i]))) 
		{
			return 0;
		}
	}

	return 1;
}

uint8_t OLED_BeginData(uint8_t first_column, uint8_t last_column,
                       uint8_t first_page, uint8_t last_page)
{
	if (!I2C_START()) {
		return 0;
	}
	uint8_t ok = I2C_WRITE(OLED_ADDR << 1) && I2C_WRITE(0x00) &&
		I2C_WRITE(0x21) && I2C_WRITE(first_column) && I2C_WRITE(last_column) &&
		I2C_WRITE(0x22) && I2C_WRITE(first_page) && I2C_WRITE(last_page);
	I2C_STOP();
	if (!ok || !I2C_START()) {
		return 0;
	}
	if (!I2C_WRITE(OLED_ADDR << 1) || !I2C_WRITE(0x40)) {
		I2C_STOP();
		return 0;
	}
	return 1;
}

uint8_t OLED_Clear(void) {
	if (!OLED_BeginData(0, 127, 0, 7)) {
		return 0;
	}

	for (uint16_t i = 0; i < 1024; i++) 
	{

		if (!I2C_WRITE(0x00)) 
		{
			I2C_STOP();
			return 0;
		}
	}

	I2C_STOP();

	return 1;
}
