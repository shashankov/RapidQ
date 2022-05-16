#include "sink.h"
#include "fifo.h"
#include "source.h"
#include "server.h"
#include "socket_monitor.h"

SC_MODULE(Top)
{
    source *initiator;
    fifo   *fifo_inst;
    server *processor;
    sink   *target;

    sc_core::sc_signal<bool> full;

    SC_CTOR(Top) {

        // Instantiate components
        initiator   = new source("initiator", 1, -1, 100);
        fifo_inst   = new fifo("fifo");
        processor   = new server("server", 2);
        target      = new sink("target", -1);

        fifo_inst->full(full);

        // Bind initiator socket to target socket
        initiator->socket.bind(fifo_inst->target);
        fifo_inst->initiator.bind(processor->target);
        processor->initiator.bind(target->socket);
    }

    ~Top() {
        delete initiator;
        delete fifo_inst;
        delete processor;
        delete target;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_MEDIUM);
    recorder::set_output_dir("./outputs/server_out");

    Top top("top");
    // trace t("src_trace", "src.tr");

    if (argc == 2) {
        sc_start(sc_time(atof(argv[1]), SC_SEC));
    } else {
        sc_start(sc_time(10000, SC_SEC));
    }
    sc_stop();

    recorder::plot("fifo_occupancy.png", {"top.initiator_inst_throughput"});
    recorder::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"});
    recorder::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
