#ifndef IIR_H
#define IIR_H

#define COEFF_Q 14
#define COEFF_SCALE (1 << COEFF_Q)

#define M_PI 3.14159265358979323846
#define M_SQRT2 1.41421356237309504880

typedef enum
{
	lowpass,
	highpass,
	bandpass,
	notch,
	peak,
	lowshelf,
	highshelf,
	none
} filter_type;

typedef struct
{
	int16_t a[3];
	int16_t b[2];

	int16_t x[2];
	int16_t y[2];
} IIR;

void init_filter(IIR *flt, filter_type type, float Fc, float Q, float peakGain, float Fs);
int16_t apply_filter(IIR *flt, int16_t s) __attribute__((section(".srodata"))) __attribute__((used));

#endif
