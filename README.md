# Tiny MiniGame Portfolio 

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

Tiny MiniGame Portfolio is a handheld game project built around an ATtiny85 and a 128 × 64 I²C OLED. The screen is mounted in portrait orientation, and three buttons handle navigation and gameplay. A fourth button resets the device to the main menu.

## On the handheld

- **Play Blackjack.** Hit or stand against the onboard dealer and choose whether to count an ace as 1 or 11. The dealer draws while its total is below 17. Its hidden card and final total appear when the round ends.
- **Display QR.** Open a preset QR code stored in the ATtiny85’s program memory. Press K4 to return to the menu from either mode.

## Controls

| Control | ATtiny85 signal | Menu | Blackjack |
| --- | --- | --- | --- |
| K1 | PB1 | Move down | Stand or value an ace at 11 |
| K2 | PB2 | Move up | Hit or value an ace at 1 |
| K3 | PB4 | Open the selected item | Start another round after the result |
| K4 | RESET (PB5) | Restart the device | Return to the main menu |

## Hardware

The firmware expects a 1 MHz CPU clock. The OLED uses I²C address `0x3C`, with SDA on PB0 and SCL on PB3. K1, K2, and K3 connect their input pins to ground when pressed. The firmware provides internal pull-ups and debounces each press.

Text and card symbols are stored in program memory and drawn directly to the OLED in portrait orientation.

## License

The firmware and associated software documentation
are licensed under the MIT License.

Hardware schematics and PCB designs are not covered
by this license.

See [LICENSE](LICENSE) for details.

## Source files

| File | Purpose |
| --- | --- |
| [`main.c`](main.c) | Menu, button handling, and portrait display rendering |
| [`Blackjack.c`](Blackjack.c) | Deck, hand scoring, and round logic |
| [`I2C_OLED.c`](I2C_OLED.c) | Software I²C and OLED driver |
| [`QR_Code.c`](QR_Code.c) | Flash-stored QR bitmap and display routine |
