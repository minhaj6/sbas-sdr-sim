# Makefile for Linux etc.

.PHONY: all clean time
all: sbas-sdr-sim waas2ems

SHELL=/bin/bash
CC=gcc
CFLAGS=-O3 -Wall -D_FILE_OFFSET_BITS=64
ifdef USER_MOTION_SIZE
CFLAGS+=-DUSER_MOTION_SIZE=$(USER_MOTION_SIZE)
endif
LDFLAGS=-lm

sbas-sdr-sim: gpssim.o sbas.o
	${CC} $^ ${LDFLAGS} -o $@

gpssim.o: .user-motion-size gpssim.h sbas.h

sbas.o waas2ems.o: sbas.h

waas2ems: waas2ems.o sbas.o
	${CC} $^ -o $@

.user-motion-size: .FORCE
	@if [ -f .user-motion-size ]; then \
		if [ "`cat .user-motion-size`" != "$(USER_MOTION_SIZE)" ]; then \
			echo "Updating .user-motion-size"; \
			echo "$(USER_MOTION_SIZE)" >| .user-motion-size; \
		fi; \
	else \
		echo "$(USER_MOTION_SIZE)" > .user-motion-size; \
	fi;

clean:
	rm -f gpssim.o sbas.o waas2ems.o sbas-sdr-sim waas2ems *.bin .user-motion-size

time: sbas-sdr-sim
	time ./sbas-sdr-sim -e examples/brdc0010.22n -u examples/circle.csv -b 1
	time ./sbas-sdr-sim -e examples/brdc0010.22n -u examples/circle.csv -b 8
	time ./sbas-sdr-sim -e examples/brdc0010.22n -u examples/circle.csv -b 16

.FORCE:

YEAR?=$(shell date +"%Y")
Y=$(patsubst 20%,%,$(YEAR))
%.$(Y)n:
	wget -q ftp://cddis.gsfc.nasa.gov/gnss/data/daily/$(YEAR)/brdc/$@.Z -O $@.Z
	uncompress $@.Z
