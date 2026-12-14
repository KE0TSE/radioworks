// SPDX-License-Identifier: MIT
// RF-B transmit waveform validation with help from 9V1BF.
/* Raw RF-B FM RAM, BT 0.49 at 4800 symbols/s and 8 kHz PCM.
 * Positive 1-bit symbols raise RF frequency on this path.
 * Q16 coefficients include the +/-1900 count scale and 20-sample delay.
 */
#define RFB_GMSK_FIRST_TAP 10u
#define RFB_GMSK_TAPS 5u
static const int32_t rfb_gmsk_pulse[5][RFB_GMSK_TAPS] = {
	{ 0, 17064, 65303786, 59187055, 10495 },
	{ 0, 233385, 97967640, 26316956, 419 },
	{ 0, 1923050, 114929811, 7665529, 10 },
	{ 19, 9716061, 113401632, 1400688, 0 },
	{ 743, 30974704, 93386572, 156381, 0 },
};
