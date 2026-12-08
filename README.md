# Tiny MiniGame Portfolio

An ATtiny85 handheld project with a three-button menu and a 128 × 64 I²C OLED mounted in portrait orientation. Play Blackjack against the onboard dealer or display a QR code stored in program flash.

## Hardware and controls

The firmware assumes a 1 MHz CPU clock and an OLED at I²C address `0x3C`. The software I²C bus uses PB0 for SDA and PB3 for SCL. Connect the three input switches between their pins and ground. The firmware enables the internal pull-ups.

| Control | ATtiny85 signal | Menu | Blackjack |
| --- | --- | --- | --- |
| K1 | PB1 | Move down | Stand or value an ace at 11 |
| K2 | PB2 | Move up | Hit or value an ace at 1 |
| K3 | PB4 | Open the selected item | Start another round after the result |
| K4 | RESET (PB5) | Restart the device | Return to the main menu |

The dealer draws until its total reaches 17 or higher. The dealer's hidden card and total are revealed at the end of the round. Press K4 to leave either Blackjack or the QR display.

## Build and flash

1. Open [`MiniGame.cproj`](MiniGame.cproj) in Microchip Studio with the ATtiny device pack installed.
2. Build the project for the ATtiny85. The build generates `MiniGame.hex` in the selected configuration folder (`Debug` or `Release`).
3. Flash the HEX file with an AVR ISP programmer. The firmware expects a 1 MHz CPU clock and the hardware RESET function to be enabled.

## Source files

| File | Purpose |
| --- | --- |
| [`main.c`](main.c) | Menu, button handling, and portrait display rendering |
| [`Blackjack.c`](Blackjack.c) | Deck, hand scoring, and round logic |
| [`I2C_OLED.c`](I2C_OLED.c) | Software I²C and OLED driver |
| [`QR_Code.c`](QR_Code.c) | Flash-stored QR bitmap and display routine |
| [`BlackJack_Test.c`](BlackJack_Test.c) | Standalone console Blackjack prototype with its own game logic |

To try the console prototype on a computer with GCC, build it separately from the firmware.

```sh
gcc -std=c99 -Wall -Wextra BlackJack_Test.c -o blackjack-console
./blackjack-console
```
