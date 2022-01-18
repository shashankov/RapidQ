CC=g++

LIB=../lib

CFLAGS=-std=c++14 -g -O0
WFLAGS=-Wall
LDFLAGS=-I../include -L../lib
LDLIBS= -lsystemc -lfaas

source_sink: source_sink.cpp $(LIB)/libfaas.a
	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

fifo: fifo.cpp $(LIB)/libfaas.a
	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

clean:
	rm -f source_sink

all: source_sink fifo