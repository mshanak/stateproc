SOURCES=SDMBNConn.c SDMBNCore.c SDMBNJson.c SDMBNConfig.c event.c discovery.c state.c proc_command.c
CC = gcc

ifeq (${PREFIX},)
PREFIX=/usr/local
endif
LIBDIR=${PREFIX}/lib
INCLUDEDIR=${PREFIX}/include
CONFDIR=${PREFIX}/etc

CFLAGS += -Wall -g -DCONFIG_DIR='"${CONFDIR}/"'
LDFLAGS += -ljson-c -lpthread -lpcap -lm -Wl,--no-undefined

build: libsdmbn.so

libsdmbn.so: ${SOURCES:.c=.o}
	$(CC) -o $@ -shared $^ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -fpic -c $^

install: build 
	install -d ${LIBDIR}
	install libsdmbn.so ${LIBDIR}/libsdmbn.so
	install -d ${INCLUDEDIR}
	install SDMBN.h ${INCLUDEDIR}/SDMBN.h
	install -d ${CONFDIR}
	if [ ! -f ${CONFDIR}/sdmbn.conf ]; then install sdmbn.conf ${CONFDIR}/sdmbn.conf; fi
	@echo "If you just update sdmbn.conf, try to remove it in the above dir first. Otherwise, it will not work."
clean:
	rm -f *.o *.so
