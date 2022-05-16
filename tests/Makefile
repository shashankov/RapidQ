.DEFAULT_GOAL := all
.PHONY: all clocked_source_sink source_sink fifo_test nfpm fast-slow_path server_test

CC=g++

LIB=../lib
INC=../include
BUILD=./build
SRC=./src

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
	make -C ..

$(BUILD)/clocked_source_sink: $(SRC)/clocked_source_sink.cpp $(INC)/clocked_source.h $(INC)/clocked_sink.h $(DEPS)
	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

$(BUILD)/source_sink: $(SRC)/source_sink.cpp $(INC)/source.h $(INC)/sink.h $(DEPS)
	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

$(BUILD)/fifo_test: $(SRC)/fifo_test.cpp $(INC)/fifo.h $(INC)/source.h $(INC)/sink.h $(DEPS)
	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

$(BUILD)/server_test: $(SRC)/server_test.cpp $(INC)/fifo.h $(INC)/source.h $(INC)/sink.h $(INC)/server.h $(DEPS)
	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

$(BUILD)/nfpm: $(SRC)/nfpm.cpp $(INC)/fifo.h $(INC)/source.h $(INC)/sink.h $(INC)/fork_overflow.h $(INC)/fork.h $(DEPS)
	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

$(BUILD)/fast-slow_path: $(SRC)/fast-slow_path.cpp $(INC)/fifo.h $(INC)/source.h $(INC)/sink.h $(INC)/fork_dd.h $(INC)/fork.h $(DEPS)
	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

clean:
	rm -f $(BUILD)/*

all: $(BUILD)/clocked_source_sink $(BUILD)/source_sink $(BUILD)/fifo_test $(BUILD)/nfpm $(BUILD)/fast-slow_path $(BUILD)/server_test
