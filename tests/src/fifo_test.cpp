#include "sink.h"
#include "fifo.h"
#include "source.h"

SC_MODULE(Top)
{
    source *initiator;
    fifo   *fifo_inst;
    sink   *target;

    sc_core::sc_signal<bool> rst;
    sc_core::sc_signal<bool> full;

    SC_CTOR(Top) {

        // Instantiate components
        initiator   = new source("initiator", 1, -1, 100);
        fifo_inst   = new fifo("fifo");
        target      = new sink("target", "2");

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
    sc_report_handler::set_verbosity_level(SC_FULL);
    rapidq::set_output_dir("./outputs/fifo_out");
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));

    Top top("top");

    char tracefile[256] = "traces/fifo.trc";
    if (argc == 2)
        strcpy(tracefile, argv[1]);
    trace t("fifo_trace", tracefile);

    rapidq::initialize_graph("fifo_test");

    rapidq::run_simulation(sc_time(10000, SC_SEC));
    rapidq::create_graph();

    // rapidq::plot("fifo_occupancy.png", {"top.initiator_inst_throughput"});
    // rapidq::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"});
    // rapidq::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
