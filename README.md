# Electronics-application-project (Group 02, Eemeli Kesti, Tommi Räisänen | Oulu University of Applied Sciences)

### This project implements an Atmega328p powered audio spectrum analyzer. Audio signals from a source such as a PC will be sampled by the microcontroller and displayed on four 8x8 NeoMatrix LED displays, as well as forwarded to an external speaker system for audio playback.  

## Feature list:
* MCU (Atmega328p) for sampling and calculating FFT / controlling displays.
* four 8x8 NeoMatrix LED Matrix displays for visualizing the data (32x8)
* 3.5mm jack for audio input.
* Button for changing between various effects and colors
* Speaker system for external audio with volume control
* 3D-printed exclosure 
* Custom PCB with power supplies for both the MCU/Matrixes (12v -> 5v) and amplifier board (12v -> 10v)

![Flowchart](docs/flowchart.png)

## Prototype

We started the project by figuring out all the parts needed, and building a prototype with an Arduino Uno and only one 8x8 matrix panel. Signal for the AD-converter was taken from a laptop, and fed to the circuit via a 3.5mm headphone jack. We found a similar project [online](https://projecthub.arduino.cc/shajeeb/32-band-audio-spectrum-visualizer-analyzer-924af5) with the only difference being the types of matrix screens used. We built the circuit and modified the example code to work on only one screen, to test if our different type of matrix screen would work. It worked flawlessly, so we proceeded to implement 3 more screens. We based the prototype circuit on the schematic below, with the only differences being slightly bigger dc blocking capacitors (330nF). 

While working on the prototype, we got the idea to implement a speaker system disassembled from an old Logitech Z130 -speaker system. At this point, we had to start thinking about the power supply for the whole system, since our MCU runs off 5V (with the screens pulling a lot of current) and the speaker board runs off 10V. We decided to use a 12v DC power supply, and step the voltage down by using two external LM2596 stepdown -converters. This worked fine for the prototyping phase, but the converters got pretty hot. Especially the LED panel supply.  

![Schema](docs/schema.png)

## Matrixes side by side (prototyping phase)
![Prototype](docs/prototype.jpg)

## Programming
The program was written in Arduino IDE, and the essential libraries used are arduinoFFT for calculating the fast fourier transforms, and AdaFruit NeoMatrix for controlling the matrixes. It is heavily base on the example [project](https://projecthub.arduino.cc/shajeeb/32-band-audio-spectrum-visualizer-analyzer-924af5), with the only major differences being the matrix library used since we opted for a different kind of display.


## Schematic and PCB design 

After prototyping phase, we had to choose what kind of microcontroller we were going to use, and we ended up with the ATmega328p because of the easy implementation, especially since we had prototyped with Arduino UNO, so the implementation was going to easier. After making the decision, we started to design our boards schematic, then went on to design the PCB when we were done with the schematic. 

For the power supplies, we decided on an AP64500-buck regulator for the LED panels and MCU because of its high current capability (5A), And an LM1085-adjustable linear regulator for the external speaker amplifier. Schottky diodes were implemented as reverse polarity protection for the 12v input and 10v output rails. Most of the unused GPIO pins of the Atmega328p were attached to pin headers for possible future use. a 3x3 bank of pin headers was used for the ISP-programming interface used to program the MCU.

![Schematic](docs/schematic.png)
![PCB](docs/pcb.png)


## Conclusions and thoughts

We both think that the project was a success, especially from the circuit standpoint, since we didn't have much experience in that field. We had a small design flaw in the circuit,  where we routed the signal pins wrongly on out PJ324M 3.5mm jack. The signal pins are routed from pins 3 and 4, where they should actually be routed from pins 2 and 4. Thankfully we could modify the final pcb and fix this issue.
![Headphone jack](docs/image.png)

We're happy with the final product, it turned out visually nice, and fully functional.

Pictures of final device below.

![finalproduct](docs/1.jpg)
![finalproduct](docs/1.png)