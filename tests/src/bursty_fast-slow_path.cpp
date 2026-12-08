#include "sink.h"
#include "fifo.h"
#include "source_mm.h"
#include "fork_burst.h"

SC_MODULE(Top)
{
    source_mm          *initiator;
    fifo               *fast_fifo;
    fifo               *slow_fifo;
    sink               *fast_server;
    sink               *slow_server;
    fork_burst         *split_fork;

    sc_core::sc_signal<bool> rst;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> fast_full, slow_full;

    SC_CTOR(Top)
    : fast_full("fast_full"), slow_full("slow_full") {

        // Instantiate components
        initiator   = new source_mm("initiator", "4", 1E6);
        fast_fifo   = new fifo("fast_fifo", -1);
        slow_fifo   = new fifo("slow_fifo", -1);
        fast_server = new sink("fast", "4");
        slow_server = new sink("slow", "1");
        split_fork  = new fork_burst("split_fork", 2, {0.1, 0.308});

        fast_fifo->full(fast_full);
        slow_fifo->full(slow_full);
        split_fork->blocked_sockets[0](fast_full);
        split_fork->blocked_sockets[1](slow_full);

        // Bind initiator socket to target socket
        initiator->socket.bind(split_fork->target);
        split_fork->initiators.bind(fast_fifo->target);
        split_fork->initiators.bind(slow_fifo->target);
        fast_fifo->initiator.bind(fast_server->socket);
        slow_fifo->initiator.bind(slow_server->socket);
    }

    ~Top() {
        delete initiator;
        delete fast_fifo;
        delete slow_fifo;
        delete fast_server;
        delete slow_server;
        delete split_fork;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_MEDIUM);
    rapidq::set_output_dir("./outputs/bursty_fast-slow_path_out");
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));

    Top top("top");
    rapidq::initialize_graph("bursty_fast-slow_path");

    if (argc == 2) {
        rapidq::run_simulation(sc_time(atof(argv[1]), SC_SEC));
    } else {
        rapidq::run_simulation(sc_time(10000, SC_SEC));
    }
    rapidq::create_graph();

    // recorder::plot("fifo_occupancy.png", {"top.initiator_throughput", "top.fast_fifo_occupancy"});
    // recorder::plot("fifo_latency.png", {"top.initiator_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fast_fifo_occupancy", "top.initiator_latency"});

    return 0;
}
