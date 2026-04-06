#include <msp430.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "LiquidCrystal_I2C.h"

void Software_Trim();                       // Software Trim to get the best DCOFTRIM value
#define MCLK_FREQ_MHZ 16

#define IBUS_FRAME_SIZE 32

uint8_t increment=0;

void CS();
void UART();
void TIMERB();

volatile uint16_t up_counter;
volatile uint16_t channel_value;

volatile uint16_t up_counter1;
volatile uint16_t channel_value1;
    
volatile uint16_t up_counter2;
volatile uint16_t channel_value2;

volatile uint16_t up_counter3;
volatile uint16_t channel_value3;


void I2C_Init(void);
void I2C_Send (int value);
void pulseEnable (int value);
void write4bits (int value);
void LCD_Send(int value, int mode) ;
void LCD_Write (char *text);
void LCD_WriteNum(unsigned int num);
void LCD_SetCursor(int col, int row);
void LCD_ClearDisplay(void);
void LCD_leftToRight(void) ;
void LCD_rightToLeft(void) ;
void LCD_Setup(void);

uint16_t TXBUF;

volatile bool frameReceived;
uint8_t ibusFrame[IBUS_FRAME_SIZE];

void processFrame()
{
    uint16_t channelData;
    uint8_t i = 0;
    uint8_t j = 0;

    for(i = 0; i < 10; i++) {

        channelData = (ibusFrame[3 + i * 2] << 8) | ibusFrame[2 + i * 2];

        char str[5];
        sprintf(str, "%d", channelData);

        for (j = 0; str[j] != '\0'; j++) {
            while(!(UCA1IFG&UCTXIFG));
            UCA1TXBUF = str[j];
        }
        while(!(UCA1IFG&UCTXIFG));
        UCA1TXBUF = ' ';
    }
    while(!(UCA1IFG&UCTXIFG));
    UCA1TXBUF = '\r';
    }


int main(void)
{
    WDTCTL = WDTPW | WDTHOLD;   // stop watchdog timer

    CS();
    I2C_Init();
    TIMERB();
    UART();

    P2DIR &=~ BIT3;
    P2REN |= BIT3;
    P2OUT |= BIT3;
    P2IES &= ~BIT3;

    P2IE |= BIT3;

    P2IFG &=~ BIT3;

    PM5CTL0 &= ~LOCKLPM5;                              // Disable the GPIO power-on default high-impedance mode
    //__bis_SR_register(GIE);

    __enable_interrupt();

    LCD_Setup();
    LCD_SetCursor(0,0);
    LCD_ClearDisplay();

    while(1){

        if (frameReceived) {
              processFrame();
              frameReceived = false;
          }

        if(increment==0){
        LCD_SetCursor(4,0);
        LCD_Write("Channel 1");

        LCD_SetCursor(7,1);
        LCD_WriteNum(channel_value);
        }


        if(increment==1){
        LCD_SetCursor(4,0);
        LCD_Write("Channel 2");

        LCD_SetCursor(7,1);
        LCD_WriteNum(channel_value1);
        }

        if(increment==2){
        LCD_SetCursor(4,0);
        LCD_Write("Channel 3");

        LCD_SetCursor(7,1);
        LCD_WriteNum(channel_value2);
        }

        if(increment==3){
        LCD_SetCursor(4,0);
        LCD_Write("Channel 4");

        LCD_SetCursor(7,1);
        LCD_WriteNum(channel_value3);
        }
    }
}

#pragma vector = USCI_B0_VECTOR
__interrupt void EUSCI_B0_I2C_ISR(void){
    UCB0TXBUF = TXBUF;                      // The value that we want to transmit is in the buffer.
}


#pragma vector=PORT2_VECTOR
__interrupt void Rutina_Port_2(void){
    ++increment;
    if (increment==4){
        increment=0;
    }
    P2IFG &=~BIT3;
}


void TIMERB(){
    // Configure P6.0, P6.1, P6.2, and P6.3 as inputs with interrupt on both edges

    P6DIR &=~ BIT0;
    P6SEL1 &=~ BIT0;
    P6SEL0 |= BIT0;

    P6DIR &=~ BIT1;
    P6SEL1 &=~ BIT1;
    P6SEL0 |= BIT1;

    P6DIR &=~ BIT2;
    P6SEL1 &=~ BIT2;
    P6SEL0 |= BIT2;

    P6DIR &=~ BIT3;
    P6SEL1 &=~ BIT3;
    P6SEL0 |= BIT3;

    // Configure Timer_B3
    TB3CTL = TBSSEL_2 | MC_2; // SMCLK, continuous mode
    TB3CCTL1 = CM_3 | CCIS_0 | CAP | CCIE; // Capture on both edges, input from CCI1B (P6.0), enable capture mode and interrupt
    TB3CCTL2 = CM_3 | CCIS_0 | CAP | CCIE; // Capture on both edges, input from CCI2B (P6.1), enable capture mode and interrupt
    TB3CCTL3 = CM_3 | CCIS_0 | CAP | CCIE; // Capture on both edges, input from CCI3B (P6.2), enable capture mode and interrupt
    TB3CCTL4 = CM_3 | CCIS_0 | CAP | CCIE; // Capture on both edges, input from CCI4B (P6.3), enable capture mode and interrupt
}

#pragma vector=TIMER3_B1_VECTOR
__interrupt void TIMER3_B1_ISR(void)
{
    switch (__even_in_range(TB3IV, TB0IV_TBIFG)) // Efficient switch-implementation
    {
        case TBxIV_NONE: break;
        case TB0IV_TBCCR1: // Interrupt from TB3CCR1
            if (!(TB3CCTL1 & CCI))
            {
                channel_value = TB3CCR1 - up_counter; // Calculate pulse width
            }
            else
            {
                up_counter = TB3CCR1; // Save timer value
            }
            break;
        case TB0IV_TBCCR2: // Interrupt from TB3CCR2
            if (!(TB3CCTL2 & CCI))
            {
                channel_value1 = TB3CCR2 - up_counter1; // Calculate pulse width
            }
            else
            {
                up_counter1 = TB3CCR2; // Save timer value
            }
            break;
        case TB0IV_TBCCR3: // Interrupt from TB3CCR3
            if (!(TB3CCTL3 & CCI))
            {
                channel_value2 = TB3CCR3 - up_counter2; // Calculate pulse width
            }
            else
            {
                up_counter2 = TB3CCR3; // Save timer value
            }
            break;
        case TB0IV_TBCCR4: // Interrupt from TB3CCR4
            if (!(TB3CCTL4 & CCI)) // If this was a high-to-low transition
            {
                channel_value3 = TB3CCR4 - up_counter3; // Calculate pulse width
            }
            else // If this was a low-to-high transition
            {
                up_counter3 = TB3CCR4; // Save timer value
            }
            break;
        case TB0IV_TBIFG: break;
    }
}

void CS(){
    __bis_SR_register(SCG0);                           // disable FLL
    CSCTL3 |= SELREF__REFOCLK;                         // Set REFO as FLL reference source
    CSCTL0 = 0;                                        // clear DCO and MOD registers
    CSCTL1 |= DCOFTRIMEN_1 | DCOFTRIM0 | DCOFTRIM1 | DCORSEL_5;                               // Set DCO = 24MHz
    CSCTL2 = FLLD_0 + 487;                             // DCOCLKDIV = 24MHz
    __delay_cycles(3);
    __bic_SR_register(SCG0);                           // enable FLL
    while(CSCTL7 & (FLLUNLOCK0 | FLLUNLOCK1));         // FLL locked

    Software_Trim();
    CSCTL4 = SELMS__DCOCLKDIV | SELA__REFOCLK;        // set default REFO(~32768Hz) as ACLK source, ACLK = 32768Hz  // default DCOCLKDIV as MCLK and SMCLK source
    CSCTL5 = DIVM_4|DIVS_0;
}

void UART(){
    //pini uart  //pag 586
    P4SEL0 |= BIT2 | BIT3;
    P1SEL0 |= BIT6 | BIT7;
    //UART

//    UCA1CTLW0 |= UCSWRST;
    UCA1CTLW0 |= UCSSEL_2;
    UCA1BRW=8;
    UCA1MCTLW = 0xD600;
    UCA1CTLW0 &= ~UCSWRST;
    //UCA1IE |= UCRXIE;

//    UCA0CTLW0 |= UCSWRST;
    UCA0CTLW0 |= UCSSEL_2;
    UCA0BRW=8;
    UCA0MCTLW = 0xD600;
    UCA0CTLW0 &= ~UCSWRST;
    UCA0IE |= UCRXIE;
}

#pragma vector=USCI_A0_VECTOR
__interrupt void USCI_A0_ISR(void)
{
    static uint8_t ibusIndex = 0;
    uint8_t receivedByte;

    switch(__even_in_range(UCA0IV,USCI_UART_UCTXCPTIFG))
    {
        case USCI_NONE: break;
        case USCI_UART_UCRXIFG:
            receivedByte = UCA0RXBUF;

            if (ibusIndex == 0 && receivedByte != 0x20) {
                break;
            }

            ibusFrame[ibusIndex] = receivedByte;
            ibusIndex = (ibusIndex + 1) % IBUS_FRAME_SIZE;

            if (ibusIndex == 0 ) {
                frameReceived = true;
            }
            break;

        case USCI_UART_UCTXIFG:
            break;

        case USCI_UART_UCSTTIFG: break;
        case USCI_UART_UCTXCPTIFG: break;
        default: break;
    }
}

void I2C_Init(void){
    //-- Configure Ports----------------------------------------------
    P1SEL1 &= ~BIT3;            // P1.3 = SCL
    P1SEL0 |=  BIT3;

    P1SEL1 &= ~BIT2;            // P1.2 = SDA
    P1SEL0 |=  BIT2;
    UCB0CTLW0 |= UCSWRST;       // Put eUSCI_B0 into software reset

    //-- Configure uUSCI_B0-------------------------------------------
    UCB0CTLW0 |= UCSSEL_2;      // Choose BRCLK = SMCLK = 1MHz
    UCB0BRW = 10;               // Divide BRCLK by 10 for SCL = 100kHz

    UCB0CTLW0 |= UCMODE_3|UCMST|UCTR;      // Put into I2C Mode
    UCB0I2CSA = 0x27;           // Slave Address = 0x27

    UCB0CTLW1 |= UCASTP_2;      // Auto stop when UCB0TBCNT reached
    UCB0TBCNT =0x05;            // Send 1 byte of data

    //-- Take eUSCI_B0 out of SW reset---------------------------------
    UCB0CTLW0 &= ~UCSWRST;      // Put eUSCI_B0 out of software reset

    UCB0IE |= UCTXIE0;          // Enable I2C_B0 Tx IRQ
}

void I2C_Send (int value){
    UCB0CTLW0 |= UCTXSTT;       // Generate a START condition.
    TXBUF = value;              // Put what you want (store the data) to transmit into the Tx buffer register. See the interrupt vector below.
}
void pulseEnable (int value){
    I2C_Send (value | En);      // En high
    __delay_cycles(150);        // enable pulse must be >450ns
    I2C_Send(value  & ~En);     // En low
    __delay_cycles(1500);       // commands need > 37us to settle
}
void write4bits (int value) {
    I2C_Send (value);
    __delay_cycles(50);
    pulseEnable (value);
}

void LCD_Send(int value, int mode) {
    int high_b = value & 0xF0;
    int low_b = (value << 4) & 0xF0;            // Shift the bits to the left and then set all bits except the ones in 0xF0 to 0.
    write4bits ( high_b | mode);                // write4bits is a function call with one arg and the arg is the result of a bitwise or | (one pipe symbol).
    write4bits ( low_b  | mode);                // The arg of write4bits uses 4 bits for the value and 4 bits for the mode.
                                                // It is being called first with high bits, then with th elow bits to write 8 bits.
}
void LCD_Write (char *text){
    unsigned int i;
    for (i=0; i < strlen(text); i++){
        LCD_Send((int)text[i], Rs | LCD_BACKLIGHT);
    }
}
void LCD_WriteNum(unsigned int num) {
    unsigned int reverseNum = 0;
    unsigned int digits = 0;                    // To use as a digit counter. For now, no digits are counted yet until we enter the first while loop.
    int i;                                      // This is for the for loop to run digits iterations.

    if (num == 0) {                             // If the user input 0 on the keypad...
        LCD_Send(0 | 0x30, Rs | LCD_BACKLIGHT); // ...then display 0 for 0% duty cycle.
    }
    else {

        while (num > 0) {
            reverseNum = reverseNum * 10 + (num % 10);
            num /= 10;
            digits++;                           // Increment digits; this means it is counting how many digits the user input from the keypad.
        }

        for(i = 0; i < digits; ++i) {           /* It will run digits iterations while it does the modulo and division operation. Now it knows how many digits
                                                it will print. This fixes the zeroes issue; now it can display #0 and 100 on the LCD successfully. */
            LCD_Send((reverseNum % 10) | 0x30, Rs | LCD_BACKLIGHT);
            reverseNum /= 10;
        }
    }
}
void LCD_SetCursor(int col, int row) {      // This function converts a column and row to a single number the LCD is expecting to set the cursor position.
    int row_offsets[] = { 0x00, 0x40, 0x14, 0x54 }; // The LCD must have an interface where the starting position of each row is 0x00, 0x40, 0x14, and 0x54.
    LCD_Send(LCD_SETDDRAMADDR | (col + row_offsets[row]),  LCD_BACKLIGHT);
}
void LCD_ClearDisplay(void){
    LCD_Send(LCD_CLEARDISPLAY,  LCD_BACKLIGHT);
    __delay_cycles(50);
}
void LCD_leftToRight(void) {
    LCD_Send(LCD_ENTRYMODESET | LCD_ENTRYLEFT | LCD_ENTRYSHIFTDECREMENT,  LCD_BACKLIGHT);
}
void LCD_rightToLeft(void) {
    LCD_Send(LCD_ENTRYMODESET | LCD_ENTRYRIGHT | LCD_ENTRYSHIFTDECREMENT,  LCD_BACKLIGHT);
}
void LCD_Setup(void){
    int _init[] = {LCD_init, LCD_init, LCD_init, LCD_4_BIT};
    int _setup[5];
    int mode = LCD_BACKLIGHT;
    _setup[0] = LCD_FUNCTIONSET | LCD_4BITMODE | LCD_2LINE | LCD_5x8DOTS;
    _setup[1] = LCD_CLEARDISPLAY;
    _setup[2] = LCD_RETURNHOME;
    _setup[3] = LCD_ENTRYMODESET | LCD_ENTRYLEFT | LCD_ENTRYSHIFTDECREMENT;
    _setup[4] = LCD_DISPLAYCONTROL | LCD_DISPLAYON | LCD_CURSOROFF | LCD_BLINKOFF;

    write4bits(_init[0]);   // Waiting for the enable function to be written.
    __delay_cycles(108000);//__delay_cycles(4500*us);  <--- equivalent to this.      It is the value we need to establish between the enable.
    write4bits(_init[1]);
    __delay_cycles(108000);
    write4bits(_init[2]);
    __delay_cycles(3600);
    write4bits(_init[3]);

    LCD_Send(_setup[0], mode);
    LCD_Send(_setup[1], mode);
    __delay_cycles(50);
    LCD_Send(_setup[2], mode);
    LCD_Send(_setup[3], mode);
    LCD_Send(_setup[4], mode);
}

void Software_Trim()
{
    unsigned int oldDcoTap = 0xffff;
    unsigned int newDcoTap = 0xffff;
    unsigned int newDcoDelta = 0xffff;
    unsigned int bestDcoDelta = 0xffff;
    unsigned int csCtl0Copy = 0;
    unsigned int csCtl1Copy = 0;
    unsigned int csCtl0Read = 0;
    unsigned int csCtl1Read = 0;
    unsigned int dcoFreqTrim = 3;
    unsigned char endLoop = 0;

    do
    {
        CSCTL0 = 0x100;                         // DCO Tap = 256
        do
        {
            CSCTL7 &= ~DCOFFG;                  // Clear DCO fault flag
        }while (CSCTL7 & DCOFFG);               // Test DCO fault flag

        __delay_cycles((unsigned int)3000 * MCLK_FREQ_MHZ);// Wait FLL lock status (FLLUNLOCK) to be stable
                                                           // Suggest to wait 24 cycles of divided FLL reference clock
        while((CSCTL7 & (FLLUNLOCK0 | FLLUNLOCK1)) && ((CSCTL7 & DCOFFG) == 0));

        csCtl0Read = CSCTL0;                   // Read CSCTL0
        csCtl1Read = CSCTL1;                   // Read CSCTL1

        oldDcoTap = newDcoTap;                 // Record DCOTAP value of last time
        newDcoTap = csCtl0Read & 0x01ff;       // Get DCOTAP value of this time
        dcoFreqTrim = (csCtl1Read & 0x0070)>>4;// Get DCOFTRIM value

        if(newDcoTap < 256)                    // DCOTAP < 256
        {
            newDcoDelta = 256 - newDcoTap;     // Delta value between DCPTAP and 256
            if((oldDcoTap != 0xffff) && (oldDcoTap >= 256)) // DCOTAP cross 256
                endLoop = 1;                   // Stop while loop
            else
            {
                dcoFreqTrim--;
                CSCTL1 = (csCtl1Read & (~DCOFTRIM)) | (dcoFreqTrim<<4);
            }
        }
        else                                   // DCOTAP >= 256
        {
            newDcoDelta = newDcoTap - 256;     // Delta value between DCPTAP and 256
            if(oldDcoTap < 256)                // DCOTAP cross 256
                endLoop = 1;                   // Stop while loop
            else
            {
                dcoFreqTrim++;
                CSCTL1 = (csCtl1Read & (~DCOFTRIM)) | (dcoFreqTrim<<4);
            }
        }

        if(newDcoDelta < bestDcoDelta)         // Record DCOTAP closest to 256
        {
            csCtl0Copy = csCtl0Read;
            csCtl1Copy = csCtl1Read;
            bestDcoDelta = newDcoDelta;
        }

    }while(endLoop == 0);                      // Poll until endLoop == 1

    CSCTL0 = csCtl0Copy;                       // Reload locked DCOTAP
    CSCTL1 = csCtl1Copy;                       // Reload locked DCOFTRIM
    while(CSCTL7 & (FLLUNLOCK0 | FLLUNLOCK1)); // Poll until FLL is locked
}
