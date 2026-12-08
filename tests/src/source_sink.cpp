#include "sink.h"
#include "source.h"
#include "socket_monitor.h"
#include <cassert>

SC_MODULE(Top)
{
    source *initiator;
    socket_monitor *monitor;
    sink    *memory;

    sc_core::sc_signal<bool> rst;

    SC_CTOR(Top) {
        // Instantiate components
        initiator = new source("initiator", 1, 10000);
        monitor   = new socket_monitor("monitor");
        memory    = new sink("memory", "10");

        // One initiator is bound directly to one target with no intervening bus

        // Bind initiator socket to target socket
        initiator->socket.bind(monitor->target);
        monitor->initiator.bind(memory->socket);
    }

    ~Top() {
        delete initiator;
        delete memory;
        delete monitor;
    }
};


int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_FULL);
    rapidq::set_output_dir("./outputs/ss_out");
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));

    Top top("top");
    rapidq::initialize_graph("source_sink");

    rapidq::run_simulation();

    assert(recorder::get_recorder("top.memory_throughput")->get_stat("count") == 10000.0);
    assert(recorder::get_recorder("top.memory_total latency")->get_stat("count") == 10000.0);
    assert(recorder::get_recorder("top.memory_total latency")->get_stat("mean") > 0.0);

    return 0;
}
