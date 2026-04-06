/*
 * File:   newmain.c
 * Author: thabang
 *
 * Created on 27 July 2025, 4:34 PM
 */


// PIC18F14K50 Configuration Bit Settings

// 'C' source line config statements

// CONFIG1L
#pragma config CPUDIV = NOCLKDIV// CPU System Clock Selection bits (No CPU System Clock divide)
#pragma config USBDIV = OFF     // USB Clock Selection bit (USB clock comes directly from the OSC1/OSC2 oscillator block; no divide)

// CONFIG1H
#pragma config FOSC = IRC       // Oscillator Selection bits (Internal RC oscillator)
#pragma config PLLEN = OFF      // 4 X PLL Enable bit (PLL is under software control)
#pragma config PCLKEN = ON      // Primary Clock Enable bit (Primary clock enabled)
#pragma config FCMEN = ON       // Fail-Safe Clock Monitor Enable (Fail-Safe Clock Monitor enabled)
#pragma config IESO = ON       // Internal/External Oscillator Switchover bit (Oscillator Switchover mode disabled)

// CONFIG2L
#pragma config PWRTEN = OFF     // Power-up Timer Enable bit (PWRT disabled)
#pragma config BOREN = SBORDIS  // Brown-out Reset Enable bits (Brown-out Reset enabled in hardware only (SBOREN is disabled))
#pragma config BORV = 19        // Brown-out Reset Voltage bits (VBOR set to 1.9 V nominal)

// CONFIG2H
#pragma config WDTEN = OFF      // Watchdog Timer Enable bit (WDT is controlled by SWDTEN bit of the WDTCON register)
#pragma config WDTPS = 32768    // Watchdog Timer Postscale Select bits (1:32768)

// CONFIG3H
#pragma config HFOFST = ON      // HFINTOSC Fast Start-up bit (HFINTOSC starts clocking the CPU without waiting for the oscillator to stablize.)
#pragma config MCLRE = ON       // MCLR Pin Enable bit (MCLR pin enabled; RA3 input pin disabled)

// CONFIG4L
#pragma config STVREN = ON      // Stack Full/Underflow Reset Enable bit (Stack full/underflow will cause Reset)
#pragma config LVP = OFF         // Single-Supply ICSP Enable bit (Single-Supply ICSP disabled)
#pragma config BBSIZ = OFF      // Boot Block Size Select bit (1kW boot block size)
#pragma config XINST = OFF      // Extended Instruction Set Enable bit (Instruction set extension and Indexed Addressing mode disabled (Legacy mode))

// CONFIG5L
#pragma config CP0 = OFF        // Code Protection bit (Block 0 not code-protected)
#pragma config CP1 = OFF        // Code Protection bit (Block 1 not code-protected)

// CONFIG5H
#pragma config CPB = OFF        // Boot Block Code Protection bit (Boot block not code-protected)
#pragma config CPD = OFF        // Data EEPROM Code Protection bit (Data EEPROM not code-protected)

// CONFIG6L
#pragma config WRT0 = OFF       // Table Write Protection bit (Block 0 not write-protected)
#pragma config WRT1 = OFF       // Table Write Protection bit (Block 1 not write-protected)

// CONFIG6H
#pragma config WRTC = OFF       // Configuration Register Write Protection bit (Configuration registers not write-protected)
#pragma config WRTB = OFF       // Boot Block Write Protection bit (Boot block not write-protected)
#pragma config WRTD = OFF       // Data EEPROM Write Protection bit (Data EEPROM not write-protected)

// CONFIG7L
#pragma config EBTR0 = OFF      // Table Read Protection bit (Block 0 not protected from table reads executed in other blocks)
#pragma config EBTR1 = OFF      // Table Read Protection bit (Block 1 not protected from table reads executed in other blocks)

// CONFIG7H
#pragma config EBTRB = OFF      // Boot Block Table Read Protection bit (Boot block not protected from table reads executed in other blocks)

// #pragma config statements should precede project file includes.
// Use project enums instead of #define for ON and OFF.

#include <xc.h>
#include <pic18f14k50.h>
#include <stdio.h>
#include "lcd.h"

#define _XTAL_FREQ 8000000  // 8 MHz

#define DISPLAY_LED LATAbits.LATA5
#define LCD_DISPLAY_OFF LATCbits.LATC7
#define VOLTAGE_SCALING_FACTOR 5

//_____ Global variables ______

uint16_t adcResult = 0;

uint8_t overflowCount = 0;
uint8_t sampling = 0;


uint8_t received_data = 0;

uint8_t turnOnDisplay = 0;
uint8_t displayAddress = 0;
uint8_t displaySample = 0;

uint8_t fsm_state = 0;


double adc_step_size = 0.0032; //vref/2^n -1  , vref = 3.3
double adc_voltage = 0;
double scaled_adc_voltage = 0;

unsigned int c_target = 0; 
unsigned int c_remainder = 0;
unsigned int c_number = 0;

char uart_buffer[30]; 
unsigned int button_counter = 0;


// ______ Function prototypes ___

void setupADC(void);
void adcSampling(void);

void setButtonInterrupt(void);

void setupEUSART(void);
void EUSART_TransmitChar(char);
void EUSART_TransmitString( char *);
double getScaledADCVoltage(double);
void buildUARTString(char*, double, double, uint16_t); 

void __interrupt() ISR(void) {
        
    if ( INTCON3bits.INT1IF || INTCON3bits.INT2IF ) { //Button External Interrupt
        
        button_counter++;                

        if( INTCON3bits.INT1IF && button_counter > 800 ){ //Button A            
            
            INTCON3bits.INT1IF = 0; 
            
            switch(fsm_state){
                case 0: {
                    fsm_state = 1; //ADC sampling
                    break;
                }
                case 1: {
                    fsm_state = 2; //Transmit via UART
                    break;
                }
                
                case 2: {
                    fsm_state = 0; // back to IDLE
                    break;
                }
                
                default : fsm_state = 0;                                                
            }
            
            turnOnDisplay = 1;
            button_counter = 0;
        }        
        else if( INTCON3bits.INT2IF && button_counter > 800 ){ //Button B
            
            INTCON3bits.INT2IF = 0;                                      
            //Toggle LCD Back-light            
            turnOnDisplay ^= 1;          
            button_counter = 0;            
        }
    }
}


void main(void) {
   
    //Set main Clock (Internal oscillator block))
    OSCCONbits.SCS0 = 1;
    OSCCONbits.SCS1 = 1;

    OSCCONbits.OSTS = 0; //Device is running from internal oscillator
    
    //Set internal clock frequency to 8MHz
    OSCCONbits.IRCF0 = 0;
    OSCCONbits.IRCF1 = 1;
    OSCCONbits.IRCF2 = 1;

    __delay_ms(500);
    
    //SET UP ADC
    ANSEL = 0b00001000;   // Set RA4 as analog input (AN3)
    TRISA = 0b00010000;   // Set RA4 as input
    
    TRISCbits.RC0 = 0;
    ANSELbits.ANS4 = 0; // RC0 is used as digital output, disable Analog
    
    setupADC();
    
    __delay_us(100);    
             
    //Set RC5, RC4, RC3, RC6, RC7, RB6 as output pins [ Display Shift Register pins]
     
    TRISCbits.TRISC5 = 0;
    TRISCbits.TRISC4 = 0;
    TRISCbits.TRISC3 = 0;
    TRISCbits.TRISC6 = 0;
    TRISCbits.TRISC7 = 0;
    TRISBbits.RB6 = 0;
    
    LATCbits.LATC5 = 0;
    LATCbits.LATC4 = 0;
    LATCbits.LATC3 = 0;
    LATCbits.LATC6 = 0;
    LATCbits.LATC7 = 0; 
    LATBbits.LATB6 = 0;
    
    //Setup button interrupt
    TRISCbits.RC1 = 1; // input
    TRISCbits.RC2 = 1; // input
    setButtonInterrupt();
    
    //Setup UART peripheral
    setupEUSART();          
    
    // Initialize LCD
    LCD_Init();
    
    __delay_ms(100);    
    
    
    INTCONbits.PEIE = 1;  // Enable peripheral interrupts
    INTCONbits.GIE = 1;   //Enable Global interrupts 
    
    adcSampling();
    
    LCD_SetCursor(0, 0);
    LCD_WriteString("IDLE");
            
    __delay_ms(100);
        
    LCD_DISPLAY_OFF = 1;
            
    while(1){               
        
        DISPLAY_LED = 1;        
        
        if( fsm_state == 0 && turnOnDisplay == 1){
            LCD_Clear();
            LCD_SetCursor(0, 0);
            LCD_WriteString("IDLE");
            
            __delay_ms(1000);
            
            turnOnDisplay = 0;
        }
        
        if( fsm_state == 1 && turnOnDisplay == 1 ){
            
            adcSampling();      
        
            // Display text
        
            LCD_SetCursor(0, 0); // First Row
            LCD_WriteString("Voltage: ");
            
            if( scaled_adc_voltage <= 0.433 ){ //ADC offset , Noise floor
                LCD_WriteString("_ _ _ ");
            }else{
                LCD_DisplayFixedPoint( c_number, c_remainder );            
                LCD_WriteChar('V');
            }
    
            LCD_SetCursor(1, 0); // Second Row
            LCD_WriteString("Mode: A  TX: OFF");
             
            __delay_ms(1000);
        }
        
        
        if( fsm_state == 2 ){
            
            adcSampling();      
        
            
            buildUARTString( uart_buffer, adc_voltage, scaled_adc_voltage, adcResult );
            
            if( turnOnDisplay == 1 ){
                // Display text
        
                LCD_SetCursor(0, 0); // First Row
                LCD_WriteString("Voltage: ");
            
                if( scaled_adc_voltage <= 0.433 ){ //ADC offset , Noise floor
                    LCD_WriteString("_ _ _ ");
                }else{
                    LCD_DisplayFixedPoint( c_number, c_remainder );            
                    LCD_WriteChar('V');
                }
    
                LCD_SetCursor(1, 0); // Second Row
                LCD_WriteString("Mode: B  TX: ON ");
            }
            
            EUSART_TransmitString(uart_buffer);
            
            __delay_ms(1000);                     
        }        
        
        if( turnOnDisplay == 0 ){
            LCD_DISPLAY_OFF = 1;
        }
        
        __delay_ms(10);
        
    }
    
    return;
}


void setupADC() {
    ADCON1 = 0b00000100;  // Set reference voltages to VREF+ and VSS
    ADCON0 = 0b00001101;  // Select AN3 (RA4), enable ADC module
    ADCON2 = 0b10101111; // FRC Clock source (600KHz), 12 TAD, ADFM = 1 (Right Justified)
}

void setButtonInterrupt(){
    
    INTCON2bits.INTEDG1 = 1; // External Interrupt 1 on rising edge
    INTCON2bits.INTEDG2 = 1; // External Interrupt 2 on rising edge
    
    INTCON3bits.INT1IE = 1; //Enable INT1 Interrupts
    INTCON3bits.INT2IE = 1; //Enable INT2 Interrupts
    
    INTCON3bits.INT1IP = 0; //Low priority
    INTCON3bits.INT2IP = 0; //Low priority
    
    
    INTCON3bits.INT1IF = 0; // Clear external Interrupt flag
    INTCON3bits.INT2IF = 0; // Clear external Interrupt flag
            
}

void setupEUSART() {
    //UART Mode = 8N1, asynchronous
    //Desired baud rate = 2400

    BAUDCONbits.BRG16 = 0; //Use 8-bit mode
    BAUDCONbits.ABDEN = 0; //Auto-baud detect is off
    BAUDCONbits.CKTXP = 0;  //Polarity - High to Low
    BAUDCONbits.ABDOVF = 0; 
    
    
    SPBRG = 12; // (_XTAL_FREQ / (64 * baud_rate)) - 1
   
    TXSTAbits.BRGH = 0;  // Low-speed baud rate

    TXSTAbits.SYNC = 0;  // Asynchronous mode
    TXSTAbits.TX9 = 0; // 8-bit transmit mode
    RCSTAbits.SPEN = 1;  // Enable serial port
    TXSTAbits.TXEN = 1;  // Enable transmitter
    RCSTAbits.CREN = 0;  // Disable receiver

    TXSTAbits.SENDB = 0;
    
    // Configure TX and RX pins as digital
    TRISBbits.TRISB7 = 1; // TX pin
    TRISBbits.TRISB5 = 1; // RX pin
}


void EUSART_TransmitChar(char data) {
    while (!TXSTAbits.TRMT); // Wait until the transmit buffer is empty
    TXREG = data; 
}

void EUSART_TransmitString( char *a){
    int i;
    for( i= 0; a[i] !='\0'; i++ ){
       EUSART_TransmitChar(a[i]);
    }
}

void adcSampling(){

    sampling = 1;
    
    // Start ADC Conversion       
    ADCON0bits.GO = 1;  // Start ADC conversion
        
    while (ADCON0bits.GO);  // Wait for conversion to complete
        
    adcResult = ((uint16_t)ADRESH << 8) | ADRESL;  
    
    
    adc_voltage = adc_step_size * adcResult;            
            
    scaled_adc_voltage = getScaledADCVoltage(adc_voltage);
            
    c_target = (unsigned int) ( scaled_adc_voltage * 100);
    c_remainder = c_target % 100;
    c_number = c_target / 100;
    
}


double getScaledADCVoltage(double adc_val){
    return ((4.534*adc_val) + 0.433);   
    //return ((4.534*adc_val) + 0.32);   
}


void buildUARTString(char* buffer, double value1, double value2, uint16_t value3 ) {
    char temp[20];
    int i = 0;
    
    // Convert first value
    int intPart1 = (int)value1;
    int fracPart1 = (int)((value1 - intPart1) * 100 + 0.5);
    if (fracPart1 < 0) fracPart1 = -fracPart1;
    
    // Convert integer part of first value
    if (intPart1 == 0) {
        buffer[i++] = '0';
    } else {        
        // Convert integer part to string
        int j = 0;
        int tempInt = intPart1;
        while (tempInt > 0) {
            temp[j++] = '0' + (tempInt % 10);
            tempInt /= 10;
        }
        // Reverse and copy
        while (j > 0) {
            buffer[i++] = temp[--j];
        }
    }
    
    // Add decimal point and fractional part for first value
    buffer[i++] = '.';
    buffer[i++] = '0' + (fracPart1 / 10);
    buffer[i++] = '0' + (fracPart1 % 10);
    buffer[i++] = ',';
    
    // Convert second value
    int intPart2 = (int)value2;
    int fracPart2 = (int)((value2 - intPart2) * 100 + 0.5);
    if (fracPart2 < 0) fracPart2 = -fracPart2;
    
    // Convert integer part of second value
    if (intPart2 == 0) {
        buffer[i++] = '0';
    } else {
        
        int j = 0;
        int tempInt = intPart2;
        while (tempInt > 0) {
            temp[j++] = '0' + (tempInt % 10);
            tempInt /= 10;
        }
        while (j > 0) {
            buffer[i++] = temp[--j];
        }
    }
    
    // Add decimal point and fractional part for second value
    buffer[i++] = '.';
    buffer[i++] = '0' + (fracPart2 / 10);
    buffer[i++] = '0' + (fracPart2 % 10);
    buffer[i++] = ',';
    
    // Convert uint16_t value
    uint16_t tempVal = value3;
    int j = 0;
    
    if (tempVal == 0) {
        buffer[i++] = '0';
    } else {
        while (tempVal > 0) {
            temp[j++] = '0' + (tempVal % 10);
            tempVal /= 10;
        }
        while (j > 0) {
            buffer[i++] = temp[--j];
        }
    }
    
    // Add newline character
    buffer[i++] = '\n';
    buffer[i] = '\0'; // Null terminate
}

