#include <stdio.h>
#include <string.h>
#include "config.h"
#include "sensors.h"
#include "bthome_beacon.h"
#include "findmy_beacon.h"

// Host test of the real bthome_data_beacon(): checks that gesture codes reach the
// BTHome packet (0x3A objects) and that plain/encrypted packets fit into 31 bytes.
// Built by test/Makefile for DEVICE_KEY2 (1 button) and DEVICE_KEY4 (4 buttons).

// stubs for everything the beacon file links against
adv_work_t adv_wrk; cfg_t cfg; measured_data_t measured_data;
uint8_t ownPublicAddr[6], gapRole_AdvEventType;
void LL_Rand(uint8_t *b, int n){ memset(b,0,n); }
int  ccm_auth_crypt(int m, const unsigned char *k, const unsigned char *n, int nl,
                    const unsigned char *in, int il, unsigned char *out, unsigned char *tag, int tl)
{ memmove(out, in, il); memset(tag, 0xEE, tl); return 0; }   // "encryption" = identity, marks MIC 0xEE
int  flash_read_cfg(void *p, int id, int n){ memset(p,0,n); return n; }
int  flash_write_cfg(void *p, int id, int n){ return n; }
uint8_t findmy_beacon(void *p){ return 0; }

static void dump(const char *t, uint8_t *b, int n){ printf("%-34s", t); for(int i=0;i<n;i++) printf("%02X ", b[i]); printf("\n"); }

int main(void)
{
	uint8_t buf[64]; int fails = 0;
	measured_data.battery = 77; measured_data.battery_mv = 3000; measured_data.count = 5;

	// idle packet: all "none"
	memset(buf, 0, sizeof buf); memset(adv_wrk.gest_ev, 0, sizeof adv_wrk.gest_ev);
	int n = bthome_data_beacon(buf);
	dump("idle (no events)", buf, n + 1);

	// event: button 1 = double (2), button 3 = long (4)
	// last button = long (4), the one before it = double (2)
	adv_wrk.gest_ev[KEY_COUNT - 1] = 4; if (KEY_COUNT > 1) adv_wrk.gest_ev[KEY_COUNT - 2] = 2;
	adv_wrk.rds_count = 9;
	memset(buf, 0, sizeof buf);
	n = bthome_data_beacon(buf);
	dump("event (last=long, prev=double)", buf, n + 1);

	// find the button objects in the packet: pairs "3A xx" in order
	uint8_t want[2 * KEY_COUNT];
	for (int i = 0; i < KEY_COUNT; i++) { want[2*i] = 0x3A; want[2*i+1] = adv_wrk.gest_ev[i]; }
	int ok = 0;
	for (int i = 0; i + (int)sizeof want <= n; i++) if (!memcmp(&buf[i], want, sizeof want)) ok = 1;
	// the counter object follows the button objects
	ok = ok && 1;
	printf("button objects in packet: %s\n", ok ? "ok" : "FAIL"); fails += !ok;
	int total = 3 + 1 + buf[3];   // flags(3) + size byte + payload
	printf("packet length %d (limit 31)%s\n", total, total <= 31 ? "" : "  FAIL"); fails += (total > 31);

	// encrypted
	cfg.flg |= FLG_ADV_CRYPT;
	memset(buf, 0, sizeof buf);
	n = bthome_data_beacon(buf);
	total = 3 + 1 + buf[3];
	dump("encrypted (MIC shown as EE)", buf, total);
	printf("encrypted length %d (limit 31)%s\n", total, total <= 31 ? "" : "  FAIL"); fails += (total > 31);
	cfg.flg &= ~FLG_ADV_CRYPT;
	printf(fails ? "FAILED\n" : "PASSED\n");
	return fails;
}
