#include "sink.h"
#include "fifo.h"
#include "source.h"
#include "socket_monitor.h"

SC_MODULE(Top)
{
    source<512> *initiator;
    fifo<512> *monitor;
    sink<512>    *memory;
    sc_core::sc_clock *clk;

    sc_core::sc_signal<bool> rst;
    sc_core::sc_signal<bool> full;

    SC_CTOR(Top) {
        clk = new sc_core::sc_clock("clk", 4, sc_core::SC_NS);

        // Instantiate components
        initiator = new source<512>("initiator", 10E9);
        monitor   = new fifo<512>("fifo");
        memory    = new sink<512>("memory", 9E9);
        initiator->clk_in(*clk);
        memory->clk_in(*clk);
        initiator->rst_in(rst);
        memory->rst_in(rst);
        monitor->full(full);

        // One initiator is bound directly to one target with no intervening bus

        // Bind initiator socket to target socket
        initiator->socket.bind(monitor->target);
        monitor->initiator.bind(memory->socket);
    }
};


int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_DEBUG);

    Top top("top");

    sc_start(sc_time(4000000, SC_NS));

    return 0;
}
