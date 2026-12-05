// Host test for gesture.c:  make -C bthome_phy6222 test
// (built with -DGESTURE_NUM=4 so that both files see the same button count)
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../source/gesture.h"

typedef struct { uint32_t t; uint8_t mask; } step_t;
typedef struct { uint32_t t; int btn; uint8_t ev; } out_t;

static out_t out[32];
static int nout;
static uint32_t tick_off;	// start near the 24-bit wrap on purpose

#define DEBOUNCE_MS 10		// as GESTURE_DEBOUNCE_MS in config.h

static void call(uint32_t ms, uint32_t edge_ms, uint8_t mask, uint32_t *next)
{
	uint8_t ev[GESTURE_NUM];
	uint32_t now  = (tick_off + GEST_MS2TICK(ms)) & GEST_TICK_MASK;
	uint32_t edge = (tick_off + GEST_MS2TICK(edge_ms)) & GEST_TICK_MASK;
	gesture_update(now, edge, mask, ev, next);
	for (int i = 0; i < GESTURE_NUM; i++)
		if (ev[i]) { out[nout].t = ms; out[nout].btn = i; out[nout].ev = ev[i]; nout++; }
}

// emulate the firmware: every pin edge re-arms the debounce timer (a pending
// gesture timer is replaced), the engine runs when it expires or when the gesture timer does
static void run(const step_t *s, int n, uint32_t end_ms)
{
	uint32_t next = 0, deadline = 0xFFFFFFFF, deb_at = 0, edge_ms = 0;
	uint8_t mask = 0;
	int k = 0, pending = 0;
	nout = 0;
	for (uint32_t t = 0; t <= end_ms; t++) {
		while (k < n && s[k].t == t) {
			mask = s[k].mask; k++;
			if (!pending) { edge_ms = t; pending = 1; }
			deb_at = t + DEBOUNCE_MS;
			deadline = 0xFFFFFFFF;			// the debounce timer replaces the gesture timer
		}
		if (pending && t == deb_at) {
			call(t, edge_ms, mask, &next);
			pending = 0;
			deadline = next ? t + next : 0xFFFFFFFF;
		} else if (!pending && t >= deadline) {
			call(t, t, mask, &next);
			deadline = next ? t + next : 0xFFFFFFFF;
		}
	}
}

static int fails;
static void expect(const char *name, int cnt, const out_t *e)
{
	int ok = (nout == cnt);
	for (int i = 0; ok && i < cnt; i++)
		ok = (out[i].btn == e[i].btn && out[i].ev == e[i].ev);
	printf("%-34s %s", name, ok ? "ok" : "FAIL");
	if (!ok) { fails++; printf("   got:"); for (int i = 0; i < nout; i++) printf(" [b%d ev%02X @%ums]", out[i].btn, out[i].ev, out[i].t); }
	printf("\n");
}

// the gesture must be reported no later than 'max_ms' after 'ref_ms' (rounding of ticks/ms: +2 ms)
static void expect_time(const char *name, int idx, uint32_t ref_ms, uint32_t delay_ms)
{
	int ok = nout > idx && out[idx].t >= ref_ms + delay_ms && out[idx].t <= ref_ms + delay_ms + 2;
	printf("%-34s %s", name, ok ? "ok" : "FAIL");
	if (!ok) { fails++; printf("   got @%ums, want %u..%u", nout > idx ? out[idx].t : 0, ref_ms + delay_ms, ref_ms + delay_ms + 2); }
	printf("\n");
}

int main(void)
{
	static const step_t click[]   = {{100,1},{160,0}};
	static const step_t dbl[]     = {{100,1},{160,0},{250,1},{310,0}};
	static const step_t trp[]     = {{100,1},{160,0},{250,1},{310,0},{400,1},{460,0}};
	static const step_t hold[]    = {{100,1},{3500,0}};
	static const step_t almost[]  = {{100,1},{450,0}};	// 350 ms: below the 400 ms threshold
	static const step_t cl_long[] = {{100,1},{160,0},{250,1},{1500,0}};
	static const step_t two_cl_l[]= {{100,1},{160,0},{250,1},{310,0},{400,1},{1500,0}};
	static const step_t slow2[]   = {{100,1},{160,0},{700,1},{760,0}};
	static const step_t multi[]   = {{100,1},{120,3},{180,2},{200,0}};
	static const step_t four[]    = {{100,1},{160,0},{250,1},{310,0},{400,1},{460,0},{500,1},{560,0}};
	static const step_t hold_cl[] = {{100,1},{2000,0},{2500,1},{2560,0}};
#define RUN(a,end) run(a,(int)(sizeof a/sizeof a[0]),end)
	int i;

	for (i = 0; i < 2; i++) {
		tick_off = i ? 0x00FFFF00UL : 0;
		printf("--- tick offset %s\n", i ? "near 24-bit wrap" : "0");
		{ out_t e[] = {{0,0,GEST_CLICK}};   RUN(click,2000);   expect("click", 1, e);
		  expect_time("  click latency = release + gap", 0, 160, GESTURE_MULTI_GAP_MS); }
		{ out_t e[] = {{0,0,GEST_DOUBLE}};  RUN(dbl,2000);     expect("double", 1, e); }
		{ out_t e[] = {{0,0,GEST_TRIPLE}};  RUN(trp,2000);     expect("triple", 1, e); }
		{ out_t e[] = {{0,0,GEST_HOLD},{0,0,GEST_HOLD_RELEASE}}; RUN(hold,5000); expect("hold + hold_release (no long)", 2, e);
		  expect_time("  hold latency = press + long", 0, 100, GESTURE_LONG_MS); }
		{ out_t e[] = {{0,0,GEST_CLICK}};   RUN(almost,3000);  expect("350 ms press = click", 1, e); }
		{ out_t e[] = {{0,0,GEST_LONG_DOUBLE}}; RUN(cl_long,3000);  expect("click + long (no release)", 1, e);
		  expect_time("  click+long latency", 0, 250, GESTURE_LONG_MS); }
		{ out_t e[] = {{0,0,GEST_LONG_TRIPLE}}; RUN(two_cl_l,3000); expect("2 clicks + long (no release)", 1, e); }
		{ out_t e[] = {{0,0,GEST_CLICK},{0,0,GEST_CLICK}}; RUN(slow2,3000); expect("two slow clicks = 2x click", 2, e); }
		{ /* b0 pressed 100..180, b1 pressed 120..200 -> two independent clicks */
		  RUN(multi,2000);
		  int ok = nout == 2 && out[0].ev == GEST_CLICK && out[1].ev == GEST_CLICK && out[0].btn != out[1].btn;
		  printf("%-34s %s", "two buttons at once", ok ? "ok" : "FAIL"); if (!ok) { fails++; for (int q=0;q<nout;q++) printf(" [b%d ev%02X @%u]", out[q].btn, out[q].ev, out[q].t);} printf("\n"); }
		{ out_t e[] = {{0,0,GEST_TRIPLE},{0,0,GEST_CLICK}}; RUN(four,2000); expect("triple then click", 2, e); }
		{ out_t e[] = {{0,0,GEST_HOLD},{0,0,GEST_HOLD_RELEASE},{0,0,GEST_CLICK}}; RUN(hold_cl,4000); expect("hold, release, then click", 3, e); }
		if (gesture_idle() == 0) { fails++; printf("FAIL: not idle at end\n"); }
	}
	printf(fails ? "\n%d FAILED\n" : "\nALL PASSED\n", fails);
	return fails != 0;
}
