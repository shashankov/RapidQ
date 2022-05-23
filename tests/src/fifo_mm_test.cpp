#include "sink.h"
#include "fifo.h"
#include "source_mm.h"
#include "socket_monitor.h"

SC_MODULE(Top)
{
    source_mm   *initiator;
    fifo        *fifo_inst;
    sink        *target;

    sc_core::sc_signal<bool> rst;
    sc_core::sc_signal<bool> full;

    SC_CTOR(Top) {

        // Instantiate components
        initiator   = new source_mm("initiator", 1, -1, 100);
        fifo_inst   = new fifo("fifo");
        target      = new sink("target", 2);

        fifo_inst->full(full);

        // Bind initiator socket to target socket
        initiator->socket.bind(fifo_inst->target);
        fifo_inst->initiator.bind(target->socket);
    }

    ~Top() {
        delete initiator;
        delete fifo_inst;
        delete target;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_MEDIUM);
    recorder::set_output_dir("./outputs/fifo_mm_out");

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
