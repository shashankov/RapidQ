CC=g++
CFLAGS=-std=c++14 -g -O0
WFLAGS=-Wall
LDFLAGS=-I../ -L../ -lsystemc -lfaas

source_sink: source_sink.cpp ../*.h
	$(CC) $(CFLAGS) $(WFLAGS) $< $(LDFLAGS) -o $@

fifo: fifo.cpp ../*.h
	$(CC) $(CFLAGS) $(WFLAGS) $< $(LDFLAGS) -o $@

clean:
	rm -f source_sink
