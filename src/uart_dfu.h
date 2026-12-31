#ifndef UART_DFU_H_
#define UART_DFU_H_

#include <stdbool.h>
#include <stdint.h>
#include "boards.h"

/* Serial DFU over a hardware UART, next to USB CDC. A board opts in by defining
 * UART_DFU_RX_PIN and UART_DFU_TX_PIN in its board.h; 115200 8N1, no flow control. */
#ifdef UART_DFU_ENABLED

void uart_dfu_init(void);
void uart_dfu_teardown(void);     // safe to call when not initialized
bool uart_dfu_read(uint8_t* ch);  // false if nothing was received
void uart_dfu_write(uint8_t ch);  // blocks until the byte is sent

#endif

#endif
