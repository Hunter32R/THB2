/*
 * gesture.h - button gesture recognition (click x1/x2/x3, long x1/x2/x3, hold)
 *
 * Event driven, no polling: the caller feeds the debounced pin state and gets
 * back the finished gestures plus the time until the next call is needed.
 * Time is in RTC ticks (32768 Hz, 24-bit counter), so it is valid across sleep.
 * The module does not depend on the SDK and can be tested on a PC.
 */
#ifndef SOURCE_GESTURE_H_
#define SOURCE_GESTURE_H_

#include <stdint.h>

#ifndef GESTURE_NUM					// number of buttons (max 8)
#include "config.h"					// KEY_COUNT, same value for every translation unit
#define GESTURE_NUM			KEY_COUNT
#endif
#ifndef GESTURE_MULTI_GAP_MS
#define GESTURE_MULTI_GAP_MS	300	// max pause between clicks of one series (= delay of a single click)
#endif
#ifndef GESTURE_LONG_MS
#define GESTURE_LONG_MS		500		// still pressed after this: hold (plain press) or click(s)+long
#endif

// BTHome button event values (object id 0x3A), see https://bthome.io/format/
enum {
	GEST_NONE        = 0x00,
	GEST_CLICK       = 0x01,
	GEST_DOUBLE      = 0x02,
	GEST_TRIPLE      = 0x03,
	GEST_LONG        = 0x04,	// not generated: a plain press and hold is GEST_HOLD
	GEST_LONG_DOUBLE = 0x05,	// click + long press (sent when the long threshold is reached)
	GEST_LONG_TRIPLE = 0x06,	// 2 clicks + long press (sent when the long threshold is reached)
	GEST_HOLD        = 0x80,	// plain press held for GESTURE_LONG_MS
	GEST_HOLD_RELEASE= 0x81		// released after a hold
};

#define GEST_TICK_HZ		32768UL
#define GEST_MS2TICK(ms)	((uint32_t)(((uint32_t)(ms) * 4096UL) / 125UL))
#define GEST_TICK_MASK		0x00FFFFFFUL

/*
 * now          - current RTC tick
 * edge_now     - RTC tick of the first pin edge that led to this call (the debounce
 *                delay is not counted: thresholds and pauses start at the real edge).
 *                Pass the same value as now if there was no edge.
 * pressed_mask - bit i = 1 if button i is pressed (already debounced)
 * ev[]         - out: gesture code of every button, GEST_NONE if nothing
 * next_ms      - out: call again after this many ms, 0 = no timer needed
 * return       - number of buttons with a new gesture
 */
int gesture_update(uint32_t now, uint32_t edge_now, uint8_t pressed_mask, uint8_t ev[GESTURE_NUM], uint32_t *next_ms);

// 1 = all buttons idle (safe to stop the timer and sleep)
int gesture_idle(void);

#endif /* SOURCE_GESTURE_H_ */
