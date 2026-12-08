#include "clocked_sink.h"
#include "clocked_source.h"
#include "socket_monitor.h"

SC_MODULE(Top)
{
    clocked_source *initiator;
    socket_monitor *monitor;
    clocked_sink    *memory;
    sc_core::sc_clock *clk;

    sc_core::sc_signal<bool> rst;

    SC_CTOR(Top) {
        clk = new sc_core::sc_clock("clk", 1, sc_core::SC_MS);

        // Instantiate components
        initiator = new clocked_source("initiator", 1, 10000);
        monitor   = new socket_monitor("monitor");
        memory    = new clocked_sink("memory", 10);
        initiator->clk_in(*clk);
        memory->clk_in(*clk);
        initiator->rst_in(rst);
        memory->rst_in(rst);

        // One initiator is bound directly to one target with no intervening bus

        // Bind initiator socket to target socket
        initiator->socket.bind(monitor->target);
        monitor->initiator.bind(memory->socket);
    }

    ~Top() {
        delete clk;
        delete initiator;
        delete memory;
        delete monitor;
    }
};


int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_FULL);
    rapidq::set_output_dir("./outputs/css_out");
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));

    Top top("top");
    rapidq::initialize_graph("clocked_source_sink");

    rapidq::run_simulation();
    rapidq::create_graph();

    return 0;
}
