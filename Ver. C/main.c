#ifndef F_CPU
#define F_CPU 1000000UL
#endif
#include <avr/io.h>
#include <avr/pgmspace.h>
#include <string.h>
#include <util/delay.h>
#include "Blackjack.h"
#include "I2C_OLED.h"
#include "QR_Code.h"
#include "font.h"

#define UP _BV(PB2)
#define DOWN _BV(PB1)
#define SELECT _BV(PB4)
#define BUTTONS (UP | DOWN | SELECT)


static uint16_t font_glyph(char c) {
	return c >= '-' && c <= '}' ? pgm_read_word(&font[(uint8_t)c - '-']) : 0;
}

static void text_row(uint8_t y, const char *text) {
	// With the panel turned left, portrait (x, y) maps to RAM (y, 63 - x).
	if (!OLED_BeginData(y, y + 7, 0, 7)) {
		return;
	}

	uint8_t length = 0;
	while (length < 16 && text[length]) {
		++length;
	}
	for (uint8_t remaining = 16; remaining; ) {
		uint16_t glyph[2];
		for (uint8_t i = 2; i; ) {
			--i;
			--remaining;
			char c = remaining < length ? text[remaining] : ' ';
			glyph[i] = font_glyph(c);
		}
		for (uint8_t row = 0; row < 8; ++row) {
			uint8_t pixels = ((glyph[0] & 7u) << 5) | ((glyph[1] & 7u) << 1);
			glyph[0] >>= 3;
			glyph[1] >>= 3;
			if (!I2C_WRITE(pixels)) {
				I2C_STOP();
				return;
			}
		}
	}
	I2C_STOP();
}

static const uint8_t large_suits[4][12] PROGMEM = {
	{0x10, 0x38, 0x38, 0x10, 0x6c, 0xfe, 0xee, 0x54, 0x38}, // Clubs
	{0x10, 0x38, 0x7c, 0xfe, 0x7c, 0x38, 0x10}, // Diamonds
	{0x6c, 0xfe, 0xfe, 0xfe, 0x7c, 0x38, 0x10}, // Hearts
	{0x10, 0x38, 0x7c, 0xfe, 0xfe, 0x6c, 0x10, 0x38}, // Spades
};

static void large_text_row(uint8_t y, const char *text) {
	if (!OLED_BeginData(y, y + 11, 0, 7)) {
		return;
	}

	uint8_t length = 0;
	while (length < 8 && text[length]) {
		++length;
	}
	// At 2x scale each character occupies one OLED page in portrait orientation.
	for (uint8_t remaining = 8; remaining; ) {
		--remaining;
		char c = remaining < length ? text[remaining] : ' ';
		const uint8_t *suit = c >= 'z' && c <= '}' ? large_suits[c - 'z'] : NULL;
		uint16_t glyph = suit ? 0 : font_glyph(c);
		for (uint8_t row = 0; row < 12; ++row) {
			uint8_t pixels = suit ? pgm_read_byte(suit + row) :
				((glyph & 4u) * 48u) | ((glyph & 2u) * 24u) | ((glyph & 1u) * 12u);
			if (!I2C_WRITE(pixels)) {
				I2C_STOP();
				return;
			}
			if (row & 1u) {
				glyph >>= 3;
			}
		}
	}
	I2C_STOP();
}

static void label(uint8_t y, PGM_P source) {
	char line[17];
	strncpy_P(line, source, sizeof line - 1);
	line[16] = '\0';
	text_row(y, line);
}

static uint8_t button(void) {
	// Require release and a stable press so holding a key cannot repeat it.
	for (;;) {
		while ((PINB & BUTTONS) != BUTTONS) {}
		_delay_ms(15);
		if ((PINB & BUTTONS) == BUTTONS) {
			break;
		}
	}
	for (;;) {
		uint8_t pressed = ~PINB & BUTTONS;
		if (pressed && !(pressed & (pressed - 1u))) {
			_delay_ms(15);
			if ((~PINB & BUTTONS) == pressed) {
				return pressed;
			}
		}
	}
}

static void hand(uint8_t y, bool dealer) {
	char line[17];
	uint8_t n = 0;
	uint8_t count = BJ_Count(dealer);
	bool large = count <= 6;
	uint8_t row_length = large ? 9 : 15;
	for (uint8_t i = 0; i < count; ++i) {
		uint8_t id = BJ_Card(dealer, i);
		static const char rank[] PROGMEM = "23456789TAJQK"; //T = 10
		line[n++] = id == UINT8_MAX ? '?' : pgm_read_byte(rank + id % 13);
		line[n++] = id == UINT8_MAX ? '?' : 'z' + id / 13;
		line[n++] = ' ';
		if (n == row_length || i + 1 == count) {
			line[n - 1] = '\0';
			if (large) {
				large_text_row(y, line);
				y += 12;
			} else {
				text_row(y, line);
				y += 8;
			}
			n = 0;
		}
	}
}

static void score(uint8_t y, bool dealer) {
	char line[] = "YOU: 00";
	if (dealer) {
		strcpy_P(line, PSTR("CPU: ??"));
	}
	if (!dealer || BJ_GetState() == BJ_FINISHED) {
		uint8_t total = BJ_Total(dealer);
		line[5] = total >= 10 ? '0' + total / 10 : ' ';
		line[6] = '0' + total % 10;
	}
	large_text_row(y, line);
}

static void play(void) {
	BJ_Start();
	for (;;) {
		OLED_Clear();
		score(0, true);
		hand(12, true);
		score(40, false);
		hand(52, false);

		BJ_State state = BJ_GetState();
		if (state == BJ_FINISHED) {
			BJ_Result result = BJ_GetResult();
			if (result == BJ_PUSH) {
				label(80, PSTR("PUSH"));
			} else if (result == BJ_WIN || result == BJ_PLAYER_BLACKJACK ||
			result == BJ_DEALER_BUST) {
				label(80, PSTR("YOU WIN"));
				} else {
				label(80, PSTR("DEALER WINS"));
			}
			label(96, PSTR("K3: PLAY AGAIN"));
			} else if (state == BJ_PLAYER) {
			label(88, PSTR("K2: HIT"));
			label(96, PSTR("K1: STAND"));
			} else {
			uint8_t card, value = 1;
			BJ_GetAce(&card, &value);
			char line[] = "ACE: 1 ";
			if (value == 11) {
				line[6] = '1';
			}
			text_row(80, line);
			label(88, PSTR("K2: 1"));
			label(96, PSTR("K1: 11"));
		}
		label(112, PSTR("K4: RESET MENU"));

		for (;;) {
			uint8_t key = button();
			if (state == BJ_FINISHED && key == SELECT) {
				BJ_Start();
				break;
			}
			if (state == BJ_PLAYER && (key == UP || key == DOWN)) {
				if (key == UP ? BJ_Hit() : BJ_Stand()) {
					break;
				}
			}
			if ((state == BJ_CHOOSE_ACE || state == BJ_REVIEW_ACE) &&
			(key == UP || key == DOWN)) {
				BJ_SetAce(key == UP ? 1 : 11);
				break;
			}
		}
	}
}

int main(void) {
	I2C_Init();
	DDRB &= ~BUTTONS;
	PORTB |= BUTTONS;
	_delay_ms(100);
	if (!OLED_Init()) {
		return 1;
	}

	TCCR0B = _BV(CS00);
	bool seeded = false;
	bool blackjack = false;
	for (;;) {
		OLED_Clear();
		label(8, PSTR("MINIGAME"));
		label(32, blackjack ? PSTR("  Display QR") : PSTR("> Display QR"));
		label(48, blackjack ? PSTR("> Play Blackjack") : PSTR("  Play Blackjack"));
		label(104, PSTR("UP/DOWN: MOVE"));
		label(112, PSTR("OK: OPEN"));

		uint8_t key = button();

		if (key == SELECT) {
			if (blackjack) {
				if (!seeded) {
					BJ_Init(TCNT0);
					seeded = true;
				}
				play();
				} else {
				OLED_Clear();
				Display_QR();
				label(104, PSTR("K4: RESET MENU"));
				for (;;) {}
			}
			} else {
			blackjack = !blackjack;
		}
	}
}

