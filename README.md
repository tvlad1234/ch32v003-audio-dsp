# ch32v003-audio-dsp
audio DSP with a 50 cent microcontroller

This demo implements a one or two band audio EQ using IIR filters on a CH32V003 microcontroller. Analog audio input is sampled by the built-in ADC at 40 KHz (for 1 IIR) or 20 kHz (for 2 IIRs) after being fed through the built-in opamp along with some passive components for scaling and biasing. This digitized input is processed using IIR filters working with Q15 samples and Q14 coefficients. The resulting samples are then sent to an R-2R DAC connected to GPIO port C.

Multiplication operations are done using [Charles Lohr's FastMultiply function](https://github.com/cnlohr/ch32fun/blob/7b16f702aba83abb88ceaae5fd9e1b4629e868c7/examples/ws2812bdemo/color_utilities.h#L139), as the CH32V003 lacks hardware multiplication instructions and GCC's implementation is quite slow. Using GCC's multiplication, the maximum achievable sample rate was 22 kHz, compared to the 40 kHz achieved with cnlohr's multiply function.

By default, the demo is configured as a two band EQ with a -6dB peak at 500 Hz and a +3dB peak at 1 kHz, sampling at 20 kHz.
![frequency response for the included configuration](docs/two_band.png)

Setting the `TWO_IIR` define to 0 disables the second IIR filter and sets the sample rate to 40 kHz.
![frequency response for only one IIR filter](docs/one_band.png)

The frequency response plotted in the diagrams above has been measured using an Analog Devices M2k instrument.

### Hardware
![the audio DSP board](docs/board.png)

### Other resources used
- https://www.earlevel.com/main/2003/02/28/biquads/ for IIR biquad theory 
- https://www.earlevel.com/main/2011/01/02/biquad-formulas/ for IIR biquad coefficient calculation formulae and function
- [various ch32fun examples](https://github.com/cnlohr/ch32fun/tree/master/examples) for ADC and timer initialization

