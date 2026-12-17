/*
 * DipStick for NanoVNA-F V2: board support (screen, clock, buttons, battery).
 * Written from scratch for this board. GPL v3 or later, like DipStick.
 */
#pragma once
#include <stdint.h>
#include "dt_fonts.h"

#define REG(a) (*(volatile uint32_t *)(a))
#define GPIOA 0x40010800
#define GPIOB 0x40010C00
#define GPIOC 0x40011000
#define GPIOD 0x40011400
#define GPIOE 0x40011800
#define G_CRL(p)  REG((p) + 0x00)
#define G_CRH(p)  REG((p) + 0x04)
#define G_IDR(p)  REG((p) + 0x08)
#define G_ODR(p)  REG((p) + 0x0C)
#define G_BSRR(p) REG((p) + 0x10)
#define PIN_HI(port, n) (G_BSRR(port) = 1u << (n))
#define PIN_LO(port, n) (G_BSRR(port) = 1u << ((n) + 16))
#define PIN_SET(port, n, v) ((v) ? PIN_HI(port, n) : PIN_LO(port, n))

/* pin modes (CRL/CRH nibble) */
#define PM_ANALOG 0x0
#define PM_IN     0x4
#define PM_IN_PUD 0x8
#define PM_OUT2   0x2
#define PM_OUT50  0x3
#define PM_OD50   0x7
#define PM_AF50   0xB

#define LCD_W 480
#define LCD_H 800
#define RGB(r, g, b) (uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))
#define C_BG     RGB(0, 0, 0)
#define C_TEXT   RGB(255, 255, 255)
#define C_MUTED  RGB(170, 170, 170)
#define C_ACCENT RGB(255, 200, 0)
#define C_GOOD   RGB(40, 220, 90)
#define C_BAD    RGB(255, 70, 70)
#define C_KEY    RGB(45, 45, 45)

extern uint32_t cpu_hz;          /* on the crystal 168000000 (Rev.C: 84000000), 64000000 on the fallback */
int  hw_clock_init(void);        /* 1 = running from the crystal, 0 = internal oscillator fallback */
void hw_gpio_init(void);
void pin_mode(uint32_t port, int pin, uint32_t mode);
void delay_ms(uint32_t ms);
void udelay(uint32_t us);
void lcd_init(void);
extern uint8_t lcd_id[3];      /* the screen's ID bytes (the bootloader shows them as "LCD:") */
extern uint8_t lcd_alt;        /* 1 = right key held at power-on */
void fill(int x, int y, int w, int h, uint16_t c);
int  text_width(const dt_font_t *f, const char *s);
/* align: 0 left, 1 centre, 2 right (x is the right edge) */
void text(int x, int y, const dt_font_t *f, uint16_t fg, uint16_t bg, int align, const char *s);
#define BTN_LEFT 1
#define BTN_MID 2
#define BTN_RIGHT 4
int  buttons(void);              /* bit mask of the keys held now */
/* Free-running clock in milliseconds (no interrupts: call it at least every 6 seconds) */
void time_init(void);
uint32_t now_ms(void);
#ifdef DT_FV2_REVC
static inline void spin(uint32_t n) { for (n /= 2; n; n--) __asm volatile ("nop"); }   /* half the clock, half the turns */
#else
static inline void spin(uint32_t n) { while (n--) __asm volatile ("nop"); }   /* about 20 ns a turn at 168 MHz */
#endif
/* Touch panel: 1 if pressed, with the raw 12-bit readings */
void touch_init(void);
int  touch_raw(int *x, int *y);
/* The update drive's flash chip, read only (call touch_init first: they share wires) */
void spi_flash_read(uint32_t addr, uint8_t *buf, uint32_t len);
/* One band of screen pixels, w x h at (x, y); each pixel has its two bytes swapped (as the SPI screens want) */
void lcd_blit_swapped(int x, int y, int w, int h, const uint16_t *px);
/* Where settings and calibrations live, 2 KB sectors. Both return 1 when the flash reads back right. */
#if defined(DT_FV2_REVC) || defined(DT_FV3)
#define FLASH2_BASE   0x0803C000u       /* no second bank: the space after the program (see link_revc.ld) */
#define FLASH2_SIZE   0xB000u           /* just what dipstick.c uses; the stock settings start at 0x08048000 */
#else
#define FLASH2_BASE   0x08080000u       /* second flash bank */
#define FLASH2_SIZE   0x80000u
#endif
#define FLASH2_SECTOR 0x800u
int  flash2_erase(uint32_t addr, uint32_t len);
int  flash2_write(uint32_t addr, const void *data, uint32_t len);
void bat_init(void);
#ifdef DT_F1
extern uint16_t bat_sw_mv[2];   /* original NanoVNA-F: the battery pin in mV with PA15 low, and with PA15 high */
int  hw_f1_is_32(void);         /* original NanoVNA-F: 1 on hardware 3.2 */
#endif
int  bat_pin_mv(void);           /* voltage at PC0 in mV */
char *fmt_int(char *b, int32_t v);
char *fmt_fix(char *b, int32_t v, int dec);   /* v is the value x 10^dec */
char *fmt_hex(char *b, uint32_t v, int digits);
