# Host (PC) unit test of the button gesture engine:  make -C bthome_phy6222/test
CC ?= gcc
all: test_gesture
	./test_gesture

# GESTURE_NUM is set on the command line so that test and gesture.c agree
test_gesture: test_gesture.c ../source/gesture.c ../source/gesture.h
	$(CC) -DGESTURE_NUM=4 -Wall -Wextra -O1 -fsanitize=address,undefined -o $@ test_gesture.c ../source/gesture.c

clean:
	rm -f test_gesture
.PHONY: all clean
