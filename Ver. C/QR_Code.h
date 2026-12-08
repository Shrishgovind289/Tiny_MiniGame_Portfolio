#ifndef QR_CODE_H
#define QR_CODE_H

#include <stdint.h>

#define QR_X           44
#define QR_WIDTH       41
#define QR_FIRST_PAGE  2
#define QR_LAST_PAGE   7

// Draw QR code onto a cleared SSD1306 display.
// Returns 1 on success, 0 on I2C failure.
uint8_t Display_QR(void);

#endif
