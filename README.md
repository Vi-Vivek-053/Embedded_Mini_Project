Inductance Measurement System Using TM4C123G Microcontroller Based on LC Resonance

The purpose of this project is to measure the inductance of an unknown inductor using the TM4C123G Tiva C microcontroller, without any external measuring instruments like an LCR meter. 
The technique used is based on the principle of LC resonance.

In this system, the unknown inductor (L) is connected with a known capacitor (C) to form an LC tank circuit, which naturally produces an oscillating signal when energized. 
The oscillation frequency depends on the inductance value. 
A Timer in Capture Mode is used to precisely measure the time period of the oscillating waveform by detecting two rising edges of the signal on pin PB4 (Timer1 CCP0 input).

Once the time period (T) is measured, the frequency (f = 1/T) is calculated. 

The calculated values of frequency and inductance are sent to a computer via UART communication, where they are displayed in real-time using a serial terminal such as Putty.
