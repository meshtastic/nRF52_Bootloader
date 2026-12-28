#include "uart_dfu.h"

#ifdef UART_DFU_ENABLED

#include "nrf_uart.h"

// The main loop stops reading while it erases or writes flash. The host waits for an ACK before
// sending the next packet, so room for one packet with every byte escaped (about 1 KB) is enough.
#define RX_BUF_SIZE 2048 // must be power of 2

static uint8_t           _rx_buf[RX_BUF_SIZE];
static volatile uint32_t _rx_head; // written by the ISR only
static volatile uint32_t _rx_tail; // written by the main loop only

void UART0_UARTE0_IRQHandler(void) {
  // Clear the event before reading RXD: the read can raise the event for the next byte in the FIFO.
  while (NRF_UART0->EVENTS_RXDRDY) {
    nrf_uart_event_clear(NRF_UART0, NRF_UART_EVENT_RXDRDY);
    uint8_t const ch = (uint8_t) NRF_UART0->RXD;

    // When full the byte is dropped: the packet then fails its CRC and the host sends it again.
    uint32_t const head = _rx_head;
    if (head - _rx_tail < RX_BUF_SIZE) {
      _rx_buf[head % RX_BUF_SIZE] = ch;
      _rx_head = head + 1;
    }
  }
}

void uart_dfu_init(void) {
  _rx_head = _rx_tail = 0;

  // Idle level is high: drive TX before connecting it, and keep an unconnected RX from floating.
  nrf_gpio_pin_set(UART_DFU_TX_PIN);
  nrf_gpio_cfg_output(UART_DFU_TX_PIN);
  nrf_gpio_cfg_input(UART_DFU_RX_PIN, NRF_GPIO_PIN_PULLUP);

  nrf_uart_txrx_pins_set(NRF_UART0, UART_DFU_TX_PIN, UART_DFU_RX_PIN);
  NRF_UART0->CONFIG = 0; // 8N1, no flow control
  nrf_uart_baudrate_set(NRF_UART0, NRF_UART_BAUDRATE_115200);
  nrf_uart_enable(NRF_UART0);

  nrf_uart_event_clear(NRF_UART0, NRF_UART_EVENT_RXDRDY);
  nrf_uart_int_enable(NRF_UART0, NRF_UART_INT_MASK_RXDRDY);
  // Above SysTick and app_timer (7): the RX FIFO holds 6 bytes.
  NVIC_SetPriority(UART0_UARTE0_IRQn, 6);
  NVIC_EnableIRQ(UART0_UARTE0_IRQn);

  NRF_UART0->TASKS_STARTRX = 1;
  NRF_UART0->TASKS_STARTTX = 1;
}

// UARTE0 shares these registers and the application uses it, so leave them at their reset values.
void uart_dfu_teardown(void) {
  NVIC_DisableIRQ(UART0_UARTE0_IRQn);
  nrf_uart_int_disable(NRF_UART0, 0xFFFFFFFF);

  NRF_UART0->TASKS_STOPRX = 1;
  NRF_UART0->TASKS_STOPTX = 1;
  nrf_uart_disable(NRF_UART0);
  nrf_uart_txrx_pins_disconnect(NRF_UART0);
  NRF_UART0->BAUDRATE = UART_BAUDRATE_BAUDRATE_Baud250000; // reset value

  nrf_uart_event_clear(NRF_UART0, NRF_UART_EVENT_RXDRDY);
  nrf_uart_event_clear(NRF_UART0, NRF_UART_EVENT_TXDRDY);
  nrf_uart_event_clear(NRF_UART0, NRF_UART_EVENT_ERROR);
  nrf_uart_event_clear(NRF_UART0, NRF_UART_EVENT_RXTO);
  nrf_uart_errorsrc_get_and_clear(NRF_UART0);
  NVIC_ClearPendingIRQ(UART0_UARTE0_IRQn);
}

bool uart_dfu_read(uint8_t* ch) {
  uint32_t const tail = _rx_tail;
  if (tail == _rx_head) return false;

  *ch = _rx_buf[tail % RX_BUF_SIZE];
  _rx_tail = tail + 1;
  return true;
}

void uart_dfu_write(uint8_t ch) {
  nrf_uart_event_clear(NRF_UART0, NRF_UART_EVENT_TXDRDY);
  nrf_uart_txd_set(NRF_UART0, ch);
  while (!nrf_uart_event_check(NRF_UART0, NRF_UART_EVENT_TXDRDY)) {}
}

#endif
