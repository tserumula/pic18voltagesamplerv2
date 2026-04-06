#include "lcd.h"
#include <xc.h>
#include <stdint.h>

#define _XTAL_FREQ 8000000 // 2MHz clock

// Helper functions
static void LCD_PulseEnable(void) {
    LCD_EN = 1;
    __delay_us(1);      // Enable pulse must be >450ns
    LCD_EN = 0;
    __delay_us(100);    // Commands need >37us to settle
}

static void LCD_SendNibble(uint8_t nibble) {
    LCD_D4 = (nibble >> 0) & 0x01;
    LCD_D5 = (nibble >> 1) & 0x01;
    LCD_D6 = (nibble >> 2) & 0x01;
    LCD_D7 = (nibble >> 3) & 0x01;
    LCD_PulseEnable();
}

static void LCD_SendByte(uint8_t data, uint8_t rs) {
    LCD_RS = rs; // Set RS (0 for command, 1 for data)
    
    // Send high nibble first
    LCD_SendNibble(data >> 4);
    // Then send low nibble
    LCD_SendNibble(data & 0x0F);
}

void LCD_Init(void) {
    // Configure LCD pins as outputs
    LCD_RS_DIR = 0;
    LCD_EN_DIR = 0;
    LCD_D4_DIR = 0;
    LCD_D5_DIR = 0;
    LCD_D6_DIR = 0;
    LCD_D7_DIR = 0;
    
    // Wait for LCD to power up (>15ms after Vcc > 4.5V)
    __delay_ms(20);
    
    // Initialization sequence for 4-bit mode
    LCD_RS = 0;
    LCD_EN = 0;
    
    // First try to set 8-bit mode
    LCD_SendNibble(0x03);
    __delay_ms(5);
    
    // Second try
    LCD_SendNibble(0x03);
    __delay_us(100);
    
    // Third try
    LCD_SendNibble(0x03);
    __delay_us(100);
    
    // Finally set to 4-bit interface
    LCD_SendNibble(0x02);
    __delay_us(100);
    
    // Now we can send commands normally
    LCD_Cmd(LCD_FUNCTION_SET | LCD_4BIT_MODE | LCD_2LINE | LCD_5x8DOTS);
    LCD_Cmd(LCD_DISPLAY_CONTROL | LCD_DISPLAY_ON | LCD_CURSOR_OFF | LCD_BLINK_OFF);
    LCD_Cmd(LCD_CLEAR_DISPLAY);
    LCD_Cmd(LCD_ENTRY_MODE_SET | LCD_ENTRY_LEFT | LCD_ENTRY_SHIFT_OFF);
    __delay_ms(2); // Clear display needs extra delay
}

void LCD_Cmd(uint8_t cmd) {
    LCD_SendByte(cmd, 0);
    if(cmd == LCD_CLEAR_DISPLAY || cmd == LCD_RETURN_HOME) {
        __delay_ms(2); // These commands need extra delay
    }
}

void LCD_WriteChar(char data) {
    LCD_SendByte(data, 1);
}

void LCD_WriteString(const char *str) {
    while(*str) {
        LCD_WriteChar(*str++);
    }
}

void LCD_SetCursor(uint8_t row, uint8_t col) {
    uint8_t address;
    
    // Calculate DDRAM address based on row
    if(row == 0) {
        address = 0x00 + col;
    } else {
        address = 0x40 + col;
    }
    
    // Set DDRAM address
    LCD_Cmd(LCD_SET_DDRAM_ADDR | address);
}

void LCD_Clear(void) {
    LCD_Cmd(LCD_CLEAR_DISPLAY);
    __delay_ms(2); // Clear display needs extra delay
}

void LCD_ShiftRight(void) {
    LCD_Cmd(LCD_CURSOR_SHIFT | 0x04 | 0x00);
}

void LCD_ShiftLeft(void) {
    LCD_Cmd(LCD_CURSOR_SHIFT | 0x00 | 0x00);
}


/**
 * Converts a 16-bit unsigned integer to a string
 * @param num The number to convert
 * @param buffer The buffer to store the string (must be at least 6 bytes)
 */
void LCD_IntToStr(uint16_t num, char* buffer) {
    uint8_t i = 0;
    
    // Handle zero case
    if (num == 0) {
        buffer[0] = '0';
        buffer[1] = '\0';
        return;
    }
    
    // Convert digits to characters in reverse order
    while (num > 0) {
        buffer[i++] = (num % 10) + '0';
        num /= 10;
    }
    buffer[i] = '\0'; // Null-terminate the string
    
    // Reverse the string
    uint8_t len = i;
    for (i = 0; i < len/2; i++) {
        char temp = buffer[i];
        buffer[i] = buffer[len-i-1];
        buffer[len-i-1] = temp;
    }
}

/**
 * Displays a 16-bit unsigned integer on the LCD
 * @param num The number to display
 * @param row The LCD row (0 or 1)
 * @param col The starting column (0-15)
 */
void LCD_DisplayNumber(uint16_t num, uint8_t row, uint8_t col) {
    char buffer[6]; // Enough for 0-65535
    LCD_IntToStr(num, buffer);
    LCD_SetCursor(row, col);
    LCD_WriteString(buffer);
}

void LCD_DisplayFixedPoint(uint8_t integerPart, uint8_t fractionalPart) {
    char buffer[6]; // Enough for "XX.XX\0"
    
    // Convert integer part (0-99)
    if( integerPart < 10 ){
        buffer[0] = 32; //space
    }else{
        buffer[0] = (integerPart / 10) + '0';
    }   
    
    buffer[1] = (integerPart % 10) + '0';
    buffer[2] = '.'; // Decimal point
    // Convert fractional part (0-99)
    buffer[3] = (fractionalPart / 10) + '0';
    buffer[4] = (fractionalPart % 10) + '0';
    buffer[5] = '\0';
    
    LCD_WriteString(buffer);
}