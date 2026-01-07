#include <math.h>
#include <stdint.h>

#include "iir.h"

/*
    Biquad IIR theory of operation:
    https://www.earlevel.com/main/2003/02/28/biquads/

    Formulae used in the init fuction:
    https://www.earlevel.com/main/2011/01/02/biquad-formulas/
*/

void init_filter( IIR *flt, filter_type type, float Fc, float Q, float peakGain, float Fs )
{
	float a0 = 0, a1 = 0, a2 = 0, b1 = 0, b2 = 0, norm = 0;

	float V = powf( 10, fabsf( peakGain ) / 20 );
	float K = tanf( M_PI * Fc / Fs );

	switch ( type )
	{
		case lowpass:
			norm = 1 / ( 1 + K / Q + K * K );
			a0 = K * K * norm;
			a1 = 2 * a0;
			a2 = a0;
			b1 = 2 * ( K * K - 1 ) * norm;
			b2 = ( 1 - K / Q + K * K ) * norm;
			break;

		case highpass:
			norm = 1 / ( 1 + K / Q + K * K );
			a0 = 1 * norm;
			a1 = -2 * a0;
			a2 = a0;
			b1 = 2 * ( K * K - 1 ) * norm;
			b2 = ( 1 - K / Q + K * K ) * norm;
			break;

		case bandpass:
			norm = 1 / ( 1 + K / Q + K * K );
			a0 = K / Q * norm;
			a1 = 0;
			a2 = -a0;
			b1 = 2 * ( K * K - 1 ) * norm;
			b2 = ( 1 - K / Q + K * K ) * norm;
			break;

		case notch:
			norm = 1 / ( 1 + K / Q + K * K );
			a0 = ( 1 + K * K ) * norm;
			a1 = 2 * ( K * K - 1 ) * norm;
			a2 = a0;
			b1 = a1;
			b2 = ( 1 - K / Q + K * K ) * norm;
			break;

		case peak:
			if ( peakGain >= 0 )
			{ // boost
				norm = 1 / ( 1 + 1 / Q * K + K * K );
				a0 = ( 1 + V / Q * K + K * K ) * norm;
				a1 = 2 * ( K * K - 1 ) * norm;
				a2 = ( 1 - V / Q * K + K * K ) * norm;
				b1 = a1;
				b2 = ( 1 - 1 / Q * K + K * K ) * norm;
			}
			else
			{ // cut
				norm = 1 / ( 1 + V / Q * K + K * K );
				a0 = ( 1 + 1 / Q * K + K * K ) * norm;
				a1 = 2 * ( K * K - 1 ) * norm;
				a2 = ( 1 - 1 / Q * K + K * K ) * norm;
				b1 = a1;
				b2 = ( 1 - V / Q * K + K * K ) * norm;
			}
			break;
		case lowshelf:
			if ( peakGain >= 0 )
			{ // boost
				norm = 1 / ( 1 + M_SQRT2 * K + K * K );
				a0 = ( 1 + sqrtf( 2 * V ) * K + V * K * K ) * norm;
				a1 = 2 * ( V * K * K - 1 ) * norm;
				a2 = ( 1 - sqrtf( 2 * V ) * K + V * K * K ) * norm;
				b1 = 2 * ( K * K - 1 ) * norm;
				b2 = ( 1 - M_SQRT2 * K + K * K ) * norm;
			}
			else
			{ // cut
				norm = 1 / ( 1 + sqrtf( 2 * V ) * K + V * K * K );
				a0 = ( 1 + M_SQRT2 * K + K * K ) * norm;
				a1 = 2 * ( K * K - 1 ) * norm;
				a2 = ( 1 - M_SQRT2 * K + K * K ) * norm;
				b1 = 2 * ( V * K * K - 1 ) * norm;
				b2 = ( 1 - sqrtf( 2 * V ) * K + V * K * K ) * norm;
			}
			break;
		case highshelf:
			if ( peakGain >= 0 )
			{ // boost
				norm = 1 / ( 1 + M_SQRT2 * K + K * K );
				a0 = ( V + sqrtf( 2 * V ) * K + K * K ) * norm;
				a1 = 2 * ( K * K - V ) * norm;
				a2 = ( V - sqrtf( 2 * V ) * K + K * K ) * norm;
				b1 = 2 * ( K * K - 1 ) * norm;
				b2 = ( 1 - M_SQRT2 * K + K * K ) * norm;
			}
			else
			{ // cut
				norm = 1 / ( V + sqrtf( 2 * V ) * K + K * K );
				a0 = ( 1 + M_SQRT2 * K + K * K ) * norm;
				a1 = 2 * ( K * K - 1 ) * norm;
				a2 = ( 1 - M_SQRT2 * K + K * K ) * norm;
				b1 = 2 * ( K * K - V ) * norm;
				b2 = ( V - sqrtf( 2 * V ) * K + K * K ) * norm;
			}
			break;

		case none:
		default:
			a0 = 1;
			a1 = 0;
			a2 = 0;
			b1 = 0;
			b2 = 0;
			break;
	}

	// convert to Q14
	flt->a[0] = (int16_t)( a0 * COEFF_SCALE );
	flt->a[1] = (int16_t)( a1 * COEFF_SCALE );
	flt->a[2] = (int16_t)( a2 * COEFF_SCALE );
	flt->b[0] = (int16_t)( -b1 * COEFF_SCALE );
	flt->b[1] = (int16_t)( -b2 * COEFF_SCALE );

	// reset filter
	flt->x[0] = 0;
	flt->x[1] = 0;
	flt->y[0] = 0;
	flt->y[1] = 0;
}

/*
    Fast multiply function from ws2812bdemo/color_utilities.h
    by Charles Lohr, original license text below:

    Color utility functions for embedded systems

    Copyright 2023 <>< Charles Lohr, under the MIT-x11 or NewBSD License, you choose!
*/

static inline uint32_t FastMultiply( uint32_t small_num, uint32_t big_num ) __attribute__( ( section( ".srodata" ) ) );
static inline uint32_t FastMultiply( uint32_t small_num, uint32_t big_num )
{
	// The CH32V003 is an EC core, so no hardware multiply. GCC's way multiply
	// is slow, so I wrote this.
	//
	// This basically does this:
	//	return small_num * big_num;
	//
	// Note: This does NOT check for zero to begin with, though this still
	// produces the correct results, it is a little weird that even if
	// small_num is zero it executes once.
	//
	// Additionally note, instead of the if( m&1 ) you can do the following:
	//  ret += multiplciant & neg(multiplicand & 1).
	//
	// BUT! Shockingly! That is slower than an extra branch! The CH32V003
	//  can branch unbelievably fast.
	//
	// This is functionally equivelent and much faster.
	//
	// Perf numbers, with small_num set to 180V.
	//  No multiply:         21.3% CPU Usage
	//  Assembly below:      42.4% CPU Usage  (1608 bytes for whole program)
	//  C version:           41.4% CPU Usage  (1600 bytes for whole program)
	//  Using GCC (__mulsi3) 65.4% CPU Usage  (1652 bytes for whole program)
	//
	// The multiply can be done manually:
	uint32_t ret = 0;
	uint32_t multiplicand = small_num;
	uint32_t mutliplicant = big_num;
	do
	{
		if ( multiplicand & 1 ) ret += mutliplicant;
		mutliplicant <<= 1;
		multiplicand >>= 1;
	} while ( multiplicand );
	return ret;

	// Which is equivelent to the following assembly (If you were curious)
	/*
	    uint32_t ret = 0;
	    asm volatile( "\n\
	        .option   rvc;\n\
	    1:	andi t0, %[small], 1\n\
	        beqz t0, 2f\n\
	        add %[ret], %[ret], %[big]\n\
	    2:	srli %[small], %[small], 1\n\
	        slli %[big], %[big], 1\n\
	        bnez %[small], 1b\n\
	    " :
	        [ret]"=&r"(ret), [big]"+&r"(big_num), [small]"+&r"(small_num) : :
	        "t0" );
	    return ret;
	*/
}


int16_t apply_filter( IIR *flt, int16_t s )
{
	/*
	int32_t accumulator = (int32_t)flt->a[0] * (int32_t)s;
	accumulator += (int32_t)flt->a[1] * (int32_t)flt->x[0];
	accumulator += (int32_t)flt->a[2] * (int32_t)flt->x[1];
	accumulator += (int32_t)flt->b[0] * (int32_t)flt->y[0];
	accumulator += (int32_t)flt->b[1] * (int32_t)flt->y[1];
	*/

	// Use cnlohr's FastMultiply instead of GCCs multiplication (V003 lacks MUL)
	int32_t accumulator = (int32_t)FastMultiply( (int32_t)flt->a[0], (int32_t)s );
	accumulator += (int32_t)FastMultiply( (int32_t)flt->a[1], (int32_t)flt->x[0] );
	accumulator += (int32_t)FastMultiply( (int32_t)flt->a[2], (int32_t)flt->x[1] );
	accumulator += (int32_t)FastMultiply( (int32_t)flt->b[0], (int32_t)flt->y[0] );
	accumulator += (int32_t)FastMultiply( (int32_t)flt->b[1], (int32_t)flt->y[1] );

	// coeffs are Q14, samples are Q15 so accumulator contents are Q29
	int16_t out = (int16_t)( accumulator >> 14 ); // shift by 29 - 15 to convert back to Q15

	// shift memory cells
	flt->x[1] = flt->x[0];
	flt->x[0] = s;

	flt->y[1] = flt->y[0];
	flt->y[0] = out;

	return out;
}
