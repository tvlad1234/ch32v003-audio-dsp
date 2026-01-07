#include "ch32fun.h"
#include <stdio.h>

#include "iir.h"

/*
	0 for one IIR instance (filter1)
	1 for two IIR instances (filter1 -> filter2)
*/
#define TWO_IIR 1

// See iir.h for available filter types

// Parameters for filter 1
#define FILTER1_TYPE peak
#define FILTER1_Fc 1000
#define FILTER1_Q 6.0
#define FILTER1_PEAK_GAIN 3.0

// Parameters for filter 2
#define FILTER2_TYPE peak
#define FILTER2_Fc 500
#define FILTER2_Q 6.0
#define FILTER2_PEAK_GAIN -6.0

#if TWO_IIR
#define SAMP_RATE 20000
#else
#define SAMP_RATE 40000
#endif

#define DEBUG_PIN PD6
volatile uint8_t led_state;

volatile IIR filter1, filter2;

void init_timer()
{
	RCC->APB2PCENR |= RCC_APB2Periph_TIM1;
	TIM1->CTLR1 |= TIM_CounterMode_Up | TIM_CKD_DIV1;
	TIM1->CTLR2 = TIM_MMS_1;
	TIM1->ATRLR = 4800000 / SAMP_RATE - 1;
	TIM1->PSC = 10 - 1;
	TIM1->RPTCR = 0;
	TIM1->SWEVGR = TIM_PSCReloadMode_Immediate;

	TIM1->CTLR1 |= TIM_CEN;
}

void init_adc()
{
	RCC->APB2PCENR |= RCC_APB2Periph_ADC1 | RCC_APB2Periph_GPIOD;

	// enable the op-amp
	EXTEN->EXTEN_CTR |= EXTEN_OPA_EN;

	// PD4 (A7, opamp output)
	GPIOD->CFGLR &= ~(0xf << (4 * 4)); // CNF = 00: Analog, MODE = 00: Input

	// Reset the ADC to init all regs
	RCC->APB2PRSTR |= RCC_APB2Periph_ADC1;
	RCC->APB2PRSTR &= ~RCC_APB2Periph_ADC1;

	// ADCCLK = 24 MHz => RCC_ADCPRE divide by 2
	RCC->CFGR0 &= ~RCC_ADCPRE;	   // Clear out the bis in case they were set
	RCC->CFGR0 |= RCC_ADCPRE_DIV2; // set it to 010xx for /2.

	// Keep CALVOL register with initial value
	ADC1->CTLR2 = ADC_ADON | ADC_EXTTRIG | ADC_ExternalTrigConv_T1_TRGO;

	// Possible times: 0->3,1->9,2->15,3->30,4->43,5->57,6->73,7->241 cycles
	ADC1->SAMPTR2 = 0 /*3 cycles*/ << (3 /*offset per channel*/ * 7 /*channel*/);

	// Set sequencer to channel 7 only
	ADC1->RSQR3 = 7;

	// Calibrate
	ADC1->CTLR2 |= ADC_RSTCAL;
	while (ADC1->CTLR2 & ADC_RSTCAL)
		;
	ADC1->CTLR2 |= ADC_CAL;
	while (ADC1->CTLR2 & ADC_CAL)
		;

	ADC1->STATR = ~ADC_FLAG_EOC;
	ADC1->CTLR1 |= ADC_IT_EOC;
	NVIC_EnableIRQ(ADC_IRQn);
}

void init_dac()
{
	RCC->APB2PCENR |= RCC_APB2Periph_GPIOC;

	GPIOC->CFGLR =
		(GPIO_Speed_10MHz | GPIO_CNF_OUT_PP) << (4 * 0) | (GPIO_Speed_10MHz | GPIO_CNF_OUT_PP) << (4 * 1) |
		(GPIO_Speed_10MHz | GPIO_CNF_OUT_PP) << (4 * 2) | (GPIO_Speed_10MHz | GPIO_CNF_OUT_PP) << (4 * 3) |
		(GPIO_Speed_10MHz | GPIO_CNF_OUT_PP) << (4 * 4) | (GPIO_Speed_10MHz | GPIO_CNF_OUT_PP) << (4 * 5) |
		(GPIO_Speed_10MHz | GPIO_CNF_OUT_PP) << (4 * 6) | (GPIO_Speed_10MHz | GPIO_CNF_OUT_PP) << (4 * 7);
}

void ADC1_IRQHandler(void) __attribute__((interrupt)) __attribute__((section(".srodata")))
__attribute__((used));
void ADC1_IRQHandler()
{
	if (ADC1->STATR & ADC_FLAG_EOC)
	{
		ADC1->STATR = ~ADC_FLAG_EOC;
		uint16_t adcraw = ADC1->RDATAR;

		int16_t s_signed = (int16_t)adcraw - 512;
		int16_t s_q15 = s_signed << 5;

#if TWO_IIR
		int16_t out1 = apply_filter(&filter1, s_q15);
		int16_t out = -apply_filter(&filter2, out1); // DAC output is inverting
#else
		int16_t out = -apply_filter(&filter1, s_q15);
#endif

		uint8_t dac_data = (uint8_t)((out >> 8) + 128);
		GPIOC->OUTDR = dac_data;

		// toggle debug pin
		funDigitalWrite(DEBUG_PIN, led_state);
		if (led_state == FUN_HIGH)
			led_state = FUN_LOW;
		else
			led_state = FUN_HIGH;
	}
}

int main()
{
	SystemInit();

	funPinMode(DEBUG_PIN, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP);

	init_filter(&filter1, FILTER1_TYPE, FILTER1_Fc, FILTER1_Q, FILTER1_PEAK_GAIN, SAMP_RATE);
	init_filter(&filter2, FILTER2_TYPE, FILTER2_Fc, FILTER2_Q, FILTER2_PEAK_GAIN, SAMP_RATE);

	// init_filter(&filter1, lowpass, 500, 0.707, 0.0, SAMP_RATE);
	// init_filter( &filter1, highpass, 500, 0.707, 0.0, SAMP_RATE );
	// init_filter( &filter1, bandpass, 1000, 5, 0.0, SAMP_RATE );
	// init_filter( &filter1, highshelf, 1000, 3.1, -6.0, SAMP_RATE );
	// init_filter( &filter1, lowshelf, 1000, 3.1, -3.0, SAMP_RATE );
	// init_filter( &filter1, notch, 500, 8.68, 24, SAMP_RATE );

	init_dac();
	init_adc();
	init_timer();

	while (1)
	{
		;
	}
}
