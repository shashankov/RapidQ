#include "sink.h"
#include "server.h"
#include "fifo.h"
#include "source_mm.h"
#include "fork_dd.h"
#include "merge.h"

SC_MODULE(Top)
{
    source_mm          *initiator;
    fifo               *fast_fifo;
    fifo               *slow_fifo;
    server             *fast_server;
    server             *slow_server;
    fork_dd            *split_fork;
    merge              *split_merge;
    sink               *last_sink;

    sc_core::sc_signal<bool> rst;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> fast_full, slow_full;

    SC_CTOR(Top)
    : fast_full("fast_full"), slow_full("slow_full") {

        // Instantiate components
        initiator   = new source_mm("initiator", "1");
        fast_fifo   = new fifo("fast_fifo", -1);
        slow_fifo   = new fifo("slow_fifo", -1);
        fast_server = new server("fast_server", "0.7");
        slow_server = new server("slow_server", "0.7");
        split_fork  = new fork_dd("fork", 2, {0.5, 0.5});
        split_merge = new merge("merge");
        last_sink   = new sink("sink", "-1");

        fast_fifo->full(fast_full);
        slow_fifo->full(slow_full);
        split_fork->blocked_sockets[0](fast_full);
        split_fork->blocked_sockets[1](slow_full);

        // Bind initiator socket to target socket
        initiator->socket.bind(split_fork->target);
        split_fork->initiators.bind(fast_fifo->target);
        split_fork->initiators.bind(slow_fifo->target);
        fast_fifo->initiator.bind(fast_server->target);
        slow_fifo->initiator.bind(slow_server->target);
        fast_server->initiator.bind(split_merge->targets);
        slow_server->initiator.bind(split_merge->targets);
        split_merge->initiator.bind(last_sink->socket);
    }

    ~Top() {
        delete initiator;
        delete fast_fifo;
        delete slow_fifo;
        delete fast_server;
        delete slow_server;
        delete split_fork;
        delete split_merge;
        delete last_sink;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_NONE);
    rapidq::set_output_dir("./outputs/fast-slow_path_out");
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));

    Top top("top");
    trace t("fifo_trace", "traces/fsp.trc");

    // rapidq::set_tracked_stat("top.sink", "total latency", "mean");
    rapidq::set_tracked_stat("top.sink", "total latency", "mean", [](double v) { return log(v); });
    rapidq::initialize_graph("fast-slow_path");

    if (argc == 4) {
        rapidq::run_simulation(sc_time(atof(argv[1]), SC_SEC), atof(argv[2]), atof(argv[3]));
    } else {
        rapidq::run_simulation(sc_time(10000, SC_SEC), 1, 1);
    }
    rapidq::create_graph();

    // recorder::plot("fifo_occupancy.png", {"top.initiator_throughput", "top.fast_fifo_occupancy"});
    // recorder::plot("fifo_latency.png", {"top.initiator_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fast_fifo_occupancy", "top.initiator_latency"});

    return 0;
}
