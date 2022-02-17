#include "sink.h"
#include "fifo.h"
#include "source.h"
#include "socket_monitor.h"

SC_MODULE(Top)
{
    source<512> *initiator;
    fifo<512>   *fifo_inst;
    sink<512>   *target;
    sc_core::sc_clock *clk;

    sc_core::sc_signal<bool> rst;
    sc_core::sc_signal<bool> full;

    SC_CTOR(Top) {
        clk = new sc_core::sc_clock("clk", 4, sc_core::SC_NS);

        // Instantiate components
        initiator   = new source<512>("initiator", 10E9, -1, 20);
        fifo_inst   = new fifo<512>("fifo");
        target      = new sink<512>("target", 15E9);

        initiator->clk_in(*clk);
        target->clk_in(*clk);
        initiator->rst_in(rst);
        target->rst_in(rst);
        fifo_inst->full(full);

        // One initiator is bound directly to one target with no intervening bus

        // Bind initiator socket to target socket
        initiator->socket.bind(fifo_inst->target);
        fifo_inst->initiator.bind(target->socket);
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_FULL);
    recorder::set_output_dir("./fifo_out");

    Top top("top");
    trace t("src_trace", "src.tr");
    
    if (argc == 2) {
        sc_start(sc_time(atof(argv[1]), SC_US));
    } else {
        sc_start(sc_time(10, SC_US));
    }

    recorder::plot("fifo_occupancy.png", {"top.initiator_throughput", "top.fifo_occupancy"});
    recorder::plot("fifo_latency.png", {"top.initiator_throughput", "top.initiator_latency"});
    recorder::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
