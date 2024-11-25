.DEFAULT_GOAL := all

CC=g++

LIB=../lib
INC=../include
BUILD=./build
SRC=./src

CFLAGS=-O3
WFLAGS=-Wall
LDFLAGS=-I../include -L../lib
LDLIBS= -lsystemc -lfaas -lcgraph -lgvc

DEPS:=$(INC)/faas_module.h \
	  $(INC)/trace.h \
	  $(INC)/property.h \
	  $(INC)/recorder.h \
	  $(LIB)/libfaas.a

$(LIB)/libfaas.a:
	make -C ..

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%: $(SRC)/%.cpp $(DEPS) | $(BUILD)
	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

clean:
	rm -f $(BUILD)/*

all: \
$(BUILD)/pigasus_fifo \
$(BUILD)/test_fifo \
$(BUILD)/pigasus_flit_fifo \
$(BUILD)/pigasus_flit_opt
