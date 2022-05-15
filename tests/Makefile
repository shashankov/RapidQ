.DEFAULT_GOAL := all

CC=g++

LIB=../lib
INC=../include

CFLAGS=-std=c++14 -O2
WFLAGS=-Wall
LDFLAGS=-I../include -L../lib
LDLIBS= -lsystemc -lfaas

DEPS:=$(INC)/faas_module.h \
      $(INC)/trace.h \
	  $(INC)/property.h \
	  $(INC)/recorder.h \
	  $(LIB)/libfaas.a

$(LIB)/libfaas.a:

clocked_source_sink: clocked_source_sink.cpp $(INC)/clocked_source.h $(INC)/clocked_sink.h $(DEPS)
	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

source_sink: source_sink.cpp $(INC)/source.h $(INC)/sink.h $(DEPS)
	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

fifo_test: fifo_test.cpp $(INC)/fifo.h $(INC)/source.h $(INC)/sink.h $(DEPS)
	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

nfpm: nfpm.cpp $(INC)/fifo.h $(INC)/source.h $(INC)/sink.h $(INC)/fork_overflow.h $(INC)/fork.h $(DEPS)
	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

clean:
	rm -f source_sink fifo_test nfpm

all: clocked_source_sink source_sink fifo_test nfpm
