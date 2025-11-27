#include <stdint.h>              // This file allows us to use fixed-size numbers such as uint32_t
#include "tm4c123gh6pm.h"        // This file contains the names of registers of Tiva C microcontroller
#include <math.h>                // This file allows us to use mathematics functions

double f;                        // This variable stores the frequency value
double L;                        // This variable stores the inductance value
double C = 11e-9;                // The capacitor value used in the circuit is 11 nanofarad (11 x 10^-9 farads)
uint32_t timePeriod;             // This variable stores the time difference between two signal pulses
uint32_t startTime, endTime;     // These store the timer values at the first and second rising edges of the signal

// ------------------- FUNCTION TO START UART COMMUNICATION -------------------
void UART0_Init(void) {
    SYSCTL_RCGCUART_R |= (1U << 0); // Turn on clock power for Universal Asynchronous Receiver Transmitter 0
    SYSCTL_RCGCGPIO_R |= (1U << 0); // Turn on clock power for General Purpose Input Output Port A
    while (!(SYSCTL_PRGPIO_R & (1U << 0))); // Wait until Port A is ready

    UART0_CTL_R &= ~(1U << 0);     // Turn off UART0 before changing its settings
    UART0_IBRD_R = 8;              // Set the main part of the baud rate for 115200 speed
    UART0_FBRD_R = 44;             // Set the decimal part of the baud rate for 115200 speed
    UART0_LCRH_R = (0x3U << 5);    // Set data size to 8 bits (normal computer data size)
    UART0_CTL_R |= (1U << 0) | (1U << 8) | (1U << 9); // Turn on UART, turn on Transmitter, turn on Receiver

    GPIO_PORTA_AFSEL_R |= 0x03;   // Allow pins PA0 and PA1 to act as UART instead of normal pins
    GPIO_PORTA_PCTL_R &= ~0xFF;   // Clear settings of PA0 and PA1
    GPIO_PORTA_PCTL_R |= 0x11;    // Set PA0 and PA1 to work as UART pins
    GPIO_PORTA_DEN_R |= 0x03;     // Allow digital operation on PA0 and PA1
}

// Send one letter or number using UART
void UART0_SendChar(char c) {
    while (UART0_FR_R & (1U << 5)); // Wait if UART is still sending earlier data
    UART0_DR_R = c;                 // Place the character in the data register to send
}

// Send a group of letters or words using UART
void UART0_SendString(const char *s) {
    while (*s) {                    // Continue until the string finishes
        UART0_SendChar(*s++);       // Send each letter one by one
    }
}

// Print a decimal (floating point) number using UART
// This function prints numbers like 123.45
void UART0_PrintDouble(const char *label, double val, int decimals) {
    uint32_t ip;     // Stores whole number value before decimal point
    double scale;
    uint32_t fp;     // Stores decimal part of number
    char buf[16];
    int idx;
    int i;

    UART0_SendString(label);  // Print the heading like "Freq(Hz):"
    UART0_SendChar(' ');      // Print a space for clarity

    if (val < 0.0) {          // If the number is negative
        UART0_SendChar('-');  // Print minus sign
        val = -val;
    }

    ip = (uint32_t)val;       // Extract the whole number part
    scale = 1.0;
    for (i = 0; i < decimals; i++) {
        scale *= 10.0;        // This helps to correctly print decimal places
    }
    fp = (uint32_t)((val - (double)ip) * scale + 0.5); // Extract decimal part properly

    idx = 0;
    if (ip == 0U) {
        UART0_SendChar('0');  // If whole number part is 0 then print 0
    } else {
        while (ip > 0U && idx < 16) {
            buf[idx++] = '0' + (ip % 10U); // Convert number to characters
            ip /= 10U;
        }
        for (i = idx - 1; i >= 0; i--) {
            UART0_SendChar(buf[i]);       // Print digits back in correct order
        }
    }

    if (decimals > 0) {
        UART0_SendChar('.');
        idx = 0;
        if (fp == 0U) {
            for (i = 0; i < decimals; i++) {
                UART0_SendChar('0');      // If decimal value is zero then print zeroes
            }
        } else {
            while (fp > 0U && idx < 16) {
                buf[idx++] = '0' + (fp % 10U); // Convert decimal part into characters
                fp /= 10U;
            }
            for (i = decimals - idx; i > 0; i--) {
                UART0_SendChar('0');        // Add required zeroes if needed
            }
            for (i = idx - 1; i >= 0; i--) {
                UART0_SendChar(buf[i]);     // Print decimal digits in correct order
            }
        }
    }
}

// ------------------- FUNCTION TO START TIMER WHICH MEASURES TIME -------------------
void Timer1_Init(void) {
    SYSCTL_RCGCTIMER_R |= 0x02;    // Turn on clock power to Timer 1
    while ((SYSCTL_PRTIMER_R & 0x02) == 0) {} // Wait until Timer 1 is ready

    TIMER1_CTL_R = 0x00;           // Stop Timer 1 for settings
    TIMER1_CFG_R = 0x04;           // Set timer to 16 bit mode
    TIMER1_TAMR_R = 0x17;          // Set timer in capture mode to record time of rising signal edge

    TIMER1_CTL_R &= ~(0xC);        // Clear edge settings
    TIMER1_CTL_R |= 0x04;          // Capture only rising edges of input signal

    TIMER1_IMR_R = 0x00;           // Turn off timer interrupt

    TIMER1_CTL_R |= 0x01;          // Start Timer 1 again
}

// Initialization of Port B pin PB4 for receiving the signal input
void PortB_Init(void) {
    SYSCTL_RCGCGPIO_R |= 0x02;     // Turn on clock for Port B
    while ((SYSCTL_PRGPIO_R & 0x02) == 0) {} // Wait until Port B is ready

    GPIO_PORTB_AFSEL_R |= 0x10;    // Enable alternate function on PB4 so it can connect to timer instead of normal pin
    GPIO_PORTB_PCTL_R = (GPIO_PORTB_PCTL_R & 0xFFF0FFFF) | 0x00070000; // Set PB4 to work as Timer 1 Capture Module
    GPIO_PORTB_DEN_R |= 0x10;      // Enable digital function for PB4
}

// Function to measure time between two rising signals from the LC tank circuit
uint32_t MeasurePeriod(void) {
    while ((TIMER1_RIS_R & 0x04) == 0) {} // Wait for the first rising edge from input signal
    startTime = TIMER1_TAR_R;            // Store the time value
    TIMER1_ICR_R = 0x04;                 // Clear flag so we can detect next edge correctly

    while ((TIMER1_RIS_R & 0x04) == 0) {} // Wait for second rising edge
    endTime = TIMER1_TAR_R;              // Store time value for second edge
    TIMER1_ICR_R = 0x04;                 // Clear flag again

    if (endTime > startTime) {
        return endTime - startTime;      // If timer has not overflowed
    } else {
        return (0xFFFF - startTime + endTime); // If timer went back to zero (overflow happened)
    }
}

// ------------------- MAIN PROGRAM STARTS HERE -------------------
int main(void) {
    PortB_Init();   // Start PB4 input pin for timer signal
    Timer1_Init();  // Start Timer to measure signal time
    UART0_Init();   // Start UART so we can see values on laptop screen

    while (1) {     // Infinite loop so program keeps measuring continuously
        timePeriod = MeasurePeriod(); // Get time between two signal peaks

        if (timePeriod > 0) { // If signal is actually coming
            f = 16000000.0 / (double)timePeriod;     // Frequency = Clock Speed / Time Difference
            L = 1.0 / (4.0 * f * f * M_PI * M_PI * C); // Calculate inductance using LC frequency formula
        } else {
            f = 0.0; // If no signal
            L = 0.0;
        }

        UART0_PrintDouble("Frequency in Hertz :", f, 2); // Print frequency value
        UART0_SendString("      ");  // Print empty space between values
        UART0_PrintDouble("Inductance in Henry :", L, 8); // Print inductance value
        UART0_SendString("\r\n"); // Go to next line for next reading

        int i;
        for(i = 0; i < 200000; i++); // Small waiting time to slow down printing
    }
}
