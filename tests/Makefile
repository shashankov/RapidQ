CC=g++

LIB=../lib
INC=../include

CFLAGS=-std=c++14 -g -O0
WFLAGS=-Wall
LDFLAGS=-I../include -L../lib
LDLIBS= -lsystemc -lfaas

DEPS:=$(INC)/faas_module.h $(INC)/trace.h $(INC)/property.h $(INC)/recorder.h $(LIB)/libfaas.a

source_sink: source_sink.cpp $(INC)/source.h $(INC)/sink.h $(DEPS)
	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

fifo: fifo.cpp $(INC)/fifo.h $(INC)/source.h $(INC)/sink.h $(DEPS)
	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

nfpm: nfpm.cpp $(INC)/fifo.h $(INC)/source.h $(INC)/sink.h $(INC)/fork_overflow.h $(INC)/fork_base.h $(DEPS)
	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

clean:
	rm -f source_sink fifo nfpm

all: source_sink fifo nfpm