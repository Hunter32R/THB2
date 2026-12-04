#include "gesture.h"

#if !defined(DEV_SERVICES) || (DEV_SERVICES & SERVICE_BUTTON)

enum {
	PH_IDLE = 0,	// nothing happens
	PH_DOWN,		// pressed, waiting for long press threshold
	PH_LONG,		// long press already sent, waiting for hold threshold
	PH_HELD,		// everything sent, waiting for release
	PH_GAP			// released, waiting for the next click of the series
};

typedef struct {
	uint8_t  pressed;
	uint8_t  phase;
	uint8_t  clicks;	// short clicks already counted in this series
	uint32_t t_ref;		// press time (DOWN/LONG) or release time (GAP)
} gest_btn_t;

static gest_btn_t gb[GESTURE_NUM];

static inline uint32_t dt(uint32_t a, uint32_t b)
{
	return (a - b) & GEST_TICK_MASK;
}

static uint8_t click_code(uint8_t n)
{
	return n >= 3 ? GEST_TRIPLE : (n == 2 ? GEST_DOUBLE : GEST_CLICK);
}

static uint8_t long_code(uint8_t n)
{
	return n >= 3 ? GEST_LONG_TRIPLE : (n == 2 ? GEST_LONG_DOUBLE : GEST_LONG);
}

// time left until the button needs attention again, 0 = nothing pending
static uint32_t remaining(const gest_btn_t *b, uint32_t now, int *pending)
{
	uint32_t need, el = dt(now, b->t_ref);
	switch (b->phase) {
	case PH_DOWN: need = GEST_MS2TICK(GESTURE_LONG_MS); break;
	case PH_LONG:
		if (GESTURE_HOLD_MS == 0) return 0;
		need = GEST_MS2TICK(GESTURE_HOLD_MS); break;
	case PH_GAP:  need = GEST_MS2TICK(GESTURE_MULTI_GAP_MS); break;
	default: return 0;
	}
	*pending = 1;
	return el >= need ? 0 : need - el;
}

int gesture_update(uint32_t now, uint8_t pressed_mask, uint8_t ev[GESTURE_NUM], uint32_t *next_ms)
{
	int n = 0;
	uint32_t best = 0xFFFFFFFFUL;
	int any = 0;

	for (int i = 0; i < GESTURE_NUM; i++) {
		gest_btn_t *b = &gb[i];
		uint8_t p = (pressed_mask >> i) & 1;
		ev[i] = GEST_NONE;

		if (p != b->pressed) {			// edge
			b->pressed = p;
			if (p) {
				b->phase = PH_DOWN;		// a series in PH_GAP keeps its clicks
				b->t_ref = now;
			} else if (b->phase == PH_DOWN) {
				if (++b->clicks >= 3) {	// triple: nothing more to wait for
					ev[i] = GEST_TRIPLE;
					b->clicks = 0;
					b->phase = PH_IDLE;
				} else {
					b->phase = PH_GAP;
					b->t_ref = now;
				}
			} else {					// released after long/hold
				b->clicks = 0;
				b->phase = PH_IDLE;
			}
		}

		if (ev[i] == GEST_NONE) {		// timeouts (one event per call)
			int pend = 0;
			if (remaining(b, now, &pend) == 0 && pend) {
				switch (b->phase) {
				case PH_DOWN:
					ev[i] = long_code(b->clicks + 1);
					b->clicks = 0;
					b->phase = GESTURE_HOLD_MS ? PH_LONG : PH_HELD;
					break;
				case PH_LONG:
					ev[i] = GEST_HOLD;
					b->phase = PH_HELD;
					break;
				case PH_GAP:
					ev[i] = click_code(b->clicks);
					b->clicks = 0;
					b->phase = PH_IDLE;
					break;
				}
			}
		}
		if (ev[i]) n++;

		int pend = 0;
		uint32_t r = remaining(b, now, &pend);
		if (pend) {
			any = 1;
			if (r < best) best = r;
		}
	}

	if (next_ms) {
		if (!any) *next_ms = 0;
		else {	// ticks -> ms, round up, never 0 while something is pending
			uint32_t ms = (best * 125UL + 4095UL) / 4096UL;
			*next_ms = ms ? ms : 1;
		}
	}
	return n;
}

int gesture_idle(void)
{
	for (int i = 0; i < GESTURE_NUM; i++)
		if (gb[i].pressed || gb[i].phase != PH_IDLE) return 0;
	return 1;
}

#endif // SERVICE_BUTTON
