#ifndef LCD_H
#define LCD_H

#include <xc.h>

// LCD pin configuration - modify these according to your connections
#define LCD_RS  LATBbits.LATB6  // Register select pin
#define LCD_EN  LATCbits.LATC7  // Enable pin

#define LCD_D4  LATCbits.LATC6  // Data bit 4
#define LCD_D5  LATCbits.LATC3  // Data bit 5
#define LCD_D6  LATCbits.LATC4  // Data bit 6
#define LCD_D7  LATCbits.LATC5  // Data bit 7

// Pin direction registers
#define LCD_RS_DIR  TRISBbits.TRISB6
#define LCD_EN_DIR  TRISCbits.TRISC7

#define LCD_D4_DIR  TRISCbits.TRISC6
#define LCD_D5_DIR  TRISCbits.TRISC3
#define LCD_D6_DIR  TRISCbits.TRISC4
#define LCD_D7_DIR  TRISCbits.TRISC5

// LCD commands
#define LCD_CLEAR_DISPLAY    0x01
#define LCD_RETURN_HOME      0x02
#define LCD_ENTRY_MODE_SET   0x04
#define LCD_DISPLAY_CONTROL  0x08
#define LCD_CURSOR_SHIFT     0x10
#define LCD_FUNCTION_SET     0x20
#define LCD_SET_CGRAM_ADDR   0x40
#define LCD_SET_DDRAM_ADDR   0x80

// Entry mode options
#define LCD_ENTRY_RIGHT      0x00
#define LCD_ENTRY_LEFT       0x02
#define LCD_ENTRY_SHIFT_ON   0x01
#define LCD_ENTRY_SHIFT_OFF  0x00

// Display control options
#define LCD_DISPLAY_ON       0x04
#define LCD_DISPLAY_OFF      0x00
#define LCD_CURSOR_ON        0x02
#define LCD_CURSOR_OFF       0x00
#define LCD_BLINK_ON         0x01
#define LCD_BLINK_OFF        0x00

// Function set options
#define LCD_8BIT_MODE        0x10
#define LCD_4BIT_MODE        0x00
#define LCD_2LINE            0x08
#define LCD_1LINE            0x00
#define LCD_5x10DOTS         0x04
#define LCD_5x8DOTS          0x00

// Prototypes
extern void LCD_Init(void);
extern void LCD_Cmd(uint8_t cmd);
extern void LCD_WriteChar(char data);
extern void LCD_WriteString(const char *str);
extern void LCD_SetCursor(uint8_t row, uint8_t col);
extern void LCD_Clear(void);
extern void LCD_ShiftRight(void);
extern void LCD_ShiftLeft(void);
extern void LCD_IntToStr(uint16_t num, char* buffer);
extern void LCD_DisplayNumber(uint16_t num, uint8_t row, uint8_t col);
extern void LCD_DisplayFixedPoint(uint8_t integerPart, uint8_t fractionalPart);

#endif