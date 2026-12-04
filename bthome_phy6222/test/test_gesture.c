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

static void call(uint32_t ms, uint8_t mask, uint32_t *next)
{
	uint8_t ev[GESTURE_NUM];
	uint32_t now = (tick_off + GEST_MS2TICK(ms)) & GEST_TICK_MASK;
	gesture_update(now, mask, ev, next);
	for (int i = 0; i < GESTURE_NUM; i++)
		if (ev[i]) { out[nout].t = ms; out[nout].btn = i; out[nout].ev = ev[i]; nout++; }
}

// emulate the firmware: call on every pin change and when the timer expires
static void run(const step_t *s, int n, uint32_t end_ms)
{
	uint32_t next = 0, deadline = 0xFFFFFFFF;
	uint8_t mask = 0;
	int k = 0;
	nout = 0;
	for (uint32_t t = 0; t <= end_ms; t++) {
		int do_call = 0;
		while (k < n && s[k].t == t) { mask = s[k].mask; k++; do_call = 1; }
		if (t >= deadline) do_call = 1;
		if (do_call) {
			call(t, mask, &next);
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

int main(void)
{
	static const step_t click[]  = {{100,1},{160,0}};
	static const step_t dbl[]    = {{100,1},{160,0},{250,1},{310,0}};
	static const step_t trp[]    = {{100,1},{160,0},{250,1},{310,0},{400,1},{460,0}};
	static const step_t lng[]    = {{100,1},{1000,0}};
	static const step_t hold[]   = {{100,1},{3500,0}};
	static const step_t cl_long[]= {{100,1},{160,0},{250,1},{1500,0}};
	static const step_t two_cl_l[]={{100,1},{160,0},{250,1},{310,0},{400,1},{1500,0}};
	static const step_t slow2[]  = {{100,1},{160,0},{700,1},{760,0}};
	static const step_t multi[]  = {{100,1},{120,3},{180,2},{200,0}};
	static const step_t four[]   = {{100,1},{160,0},{250,1},{310,0},{400,1},{460,0},{500,1},{560,0}};
	int i;

	for (i = 0; i < 2; i++) {
		tick_off = i ? 0x00FFFF00UL : 0;
		printf("--- tick offset %s\n", i ? "near 24-bit wrap" : "0");
		{ out_t e[] = {{0,0,GEST_CLICK}};       run(click,(int)(sizeof click/sizeof click[0]),2000);   expect("click", 1, e); }
		{ out_t e[] = {{0,0,GEST_DOUBLE}};      run(dbl,(int)(sizeof dbl/sizeof dbl[0]),2000);     expect("double", 1, e); }
		{ out_t e[] = {{0,0,GEST_TRIPLE}};      run(trp,(int)(sizeof trp/sizeof trp[0]),2000);     expect("triple", 1, e); }
		{ out_t e[] = {{0,0,GEST_LONG}};        run(lng,(int)(sizeof lng/sizeof lng[0]),2000);     expect("long", 1, e); }
		{ out_t e[] = {{0,0,GEST_LONG},{0,0,GEST_HOLD}}; run(hold,(int)(sizeof hold/sizeof hold[0]),5000); expect("long + hold", 2, e); }
		{ out_t e[] = {{0,0,GEST_LONG_DOUBLE}}; run(cl_long,(int)(sizeof cl_long/sizeof cl_long[0]),3000); expect("click + long", 1, e); }
		{ out_t e[] = {{0,0,GEST_LONG_TRIPLE}}; run(two_cl_l,(int)(sizeof two_cl_l/sizeof two_cl_l[0]),3000);expect("2 clicks + long", 1, e); }
		{ out_t e[] = {{0,0,GEST_CLICK},{0,0,GEST_CLICK}}; run(slow2,(int)(sizeof slow2/sizeof slow2[0]),3000); expect("two slow clicks = 2x click", 2, e); }
		{ /* b0 pressed 100..180, b1 pressed 120..200 -> two independent clicks */
		  run(multi,(int)(sizeof multi/sizeof multi[0]),2000);
		  int ok = nout == 2 && out[0].ev == GEST_CLICK && out[1].ev == GEST_CLICK && out[0].btn != out[1].btn;
		  printf("%-34s %s", "two buttons at once", ok ? "ok" : "FAIL"); if (!ok) { fails++; for (int q=0;q<nout;q++) printf(" [b%d ev%02X @%u]", out[q].btn, out[q].ev, out[q].t);} printf("\n"); }
		{ out_t e[] = {{0,0,GEST_TRIPLE},{0,0,GEST_CLICK}}; run(four,(int)(sizeof four/sizeof four[0]),2000); expect("triple then click", 2, e); }
		if (gesture_idle() == 0) { fails++; printf("FAIL: not idle at end\n"); }
	}
	printf(fails ? "\n%d FAILED\n" : "\nALL PASSED\n", fails);
	return fails != 0;
}
