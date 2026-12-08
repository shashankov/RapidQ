#include "sink.h"
#include "fifo.h"
#include "socket_monitor.h"
#include "source_mm.h"

#include <iostream>
using namespace std;

SC_MODULE(Top)
{
    source_mm   *initiator;
    socket_monitor *monitor;
    fifo        *fifo_inst;
    sink        *target;

    sc_core::sc_signal<bool> rst;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> full;

    SC_CTOR(Top) {

        // Instantiate components
        initiator   = new source_mm("initiator", "1", -1, 100);
        monitor     = new socket_monitor("monitor");
        fifo_inst   = new fifo("fifo");
        target      = new sink("target", "10");

        fifo_inst->full(full);

        // Bind initiator socket to target socket
        initiator->socket.bind(monitor->target);
        monitor->initiator.bind(fifo_inst->target);
        fifo_inst->initiator.bind(target->socket);
    }

    ~Top() {
        delete initiator;
        delete monitor;
        delete fifo_inst;
        delete target;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_FULL);
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));

    rapidq::set_output_dir("./outputs/on_off_out");

    Top top("top");

    char tracefile[256] = "traces/on_off.trc";
    if (argc == 2)
        strcpy(tracefile, argv[1]);
    trace t("fifo_trace", tracefile);

    rapidq::initialize_graph("on_off_test");
    rapidq::run_simulation(sc_time(10000, SC_SEC));
    rapidq::create_graph();

    rapidq::event_plot("on_off.png", {"top.monitor_transport"}, true);
    // recorder::plot("fifo_occupancy.png", {"top.initiator_inst_throughput"});
    // recorder::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
