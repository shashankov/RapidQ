#include "sink.h"
#include "fifo.h"
#include "source.h"
#include "merge.h"

SC_MODULE(Top)
{
    source             *initiator_1;
    source             *initiator_2;
    fifo               *server_fifo;
    sink               *server;
    merge              *flow_merge;

    sc_core::sc_signal<bool> rst;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> full;

    SC_CTOR(Top)
    : full("ull") {

        // Instantiate components
        initiator_1     = new source("initiator_1", 4, 1E6);
        initiator_2     = new source("initiator_2", 4, 1E6);
        server_fifo     = new fifo("server_fifo", -1);
        server          = new sink("server", "10");
        flow_merge      = new merge("flow_merge");

        server_fifo->full(full);

        // Bind initiator socket to target socket
        initiator_1->socket.bind(flow_merge->targets);
        initiator_2->socket.bind(flow_merge->targets);
        flow_merge->initiator.bind(server_fifo->target);
        server_fifo->initiator.bind(server->socket);
    }

    ~Top() {
        delete initiator_1;
        delete initiator_2;
        delete server_fifo;
        delete server;
        delete flow_merge;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_MEDIUM);
    rapidq::set_output_dir("./outputs/merge_out");
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));

    Top top("top");
    rapidq::initialize_graph("merge_test");

    if (argc == 2) {
        rapidq::run_simulation(sc_time(atof(argv[1]), SC_SEC));
    } else {
        rapidq::run_simulation();
    }
    rapidq::create_graph();

    // recorder::plot("fifo_occupancy.png", {"top.initiator_throughput", "top.fast_fifo_occupancy"});
    // recorder::plot("fifo_latency.png", {"top.initiator_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fast_fifo_occupancy", "top.initiator_latency"});

    return 0;
}
