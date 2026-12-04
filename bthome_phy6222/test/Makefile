# Host (PC) unit tests:  make -C bthome_phy6222/test
#  - test_gesture: gesture recognition engine
#  - test_beacon : BTHome packet built by the real bthome_beacon.c (KEY2 and KEY4)
CC ?= gcc
SDK_INC := $(addprefix -I,$(sort $(dir $(shell find ../SDK -name '*.h'))))
DEFS := -DARMCM0 -DBROADCASTER_CFG=0x01 -DCENTRAL_CFG=0x08 -DCFG_SLEEP_MODE=PWR_MODE_SLEEP \
        -DCLK_16M_ONLY=1 -DDEBUG_INFO=0 -DDEF_GAPBOND_MGR_ENABLE=0 -DENABLE_LOG_ROM_=0 \
        -DHOST_CONFIG=0x04 -DLL_DEBUG_NONE=1 -DMAX_NUM_LL_CONN=1 -DMTU_SIZE=240 \
        -DOBSERVER_CFG=0x02 -DOSALMEM_METRICS=0 -DOSAL_CBTIMER_NUM_TASKS=1 \
        -DOTA_TYPE=OTA_TYPE_NONE -DPERIPHERAL_CFG=0x04 -DPHY_MCU_TYPE=MCU_BUMBEE_M0 \
        -DSTACK_MAX_SRAM=1 -DTEST_RTC_DELTA=1 -DUSE_FS=0 -D__GCC

all: test_gesture test_beacon_KEY2 test_beacon_KEY4
	./test_gesture
	./test_beacon_KEY2
	./test_beacon_KEY4

# GESTURE_NUM is set on the command line so that test and gesture.c agree
test_gesture: test_gesture.c ../source/gesture.c ../source/gesture.h
	$(CC) -DGESTURE_NUM=4 -Wall -Wextra -O1 -fsanitize=address,undefined -o $@ test_gesture.c ../source/gesture.c

test_beacon_%: test_beacon.c ../source/bthome_beacon.c ../source/config.h ../source/gesture.h
	$(CC) -w -I../source $(SDK_INC) $(DEFS) -DDEVICE=DEVICE_$* -o $@ test_beacon.c ../source/bthome_beacon.c

clean:
	rm -f test_gesture test_beacon_KEY2 test_beacon_KEY4
.PHONY: all clean
