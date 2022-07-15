#include "sink.h"
#include "fifo.h"
#include "source.h"
#include "fork_dd.h"

SC_MODULE(Top)
{
    source             *initiator;
    fifo               *fast_fifo;
    fifo               *slow_fifo;
    sink               *fast_server;
    sink               *slow_server;
    fork_dd            *split_fork;

    sc_core::sc_signal<bool> rst;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> fast_full, slow_full;

    SC_CTOR(Top)
    : fast_full("fast_full"), slow_full("slow_full") {

        // Instantiate components
        initiator   = new source("initiator", 4, 1E6);
        fast_fifo   = new fifo("fast_fifo", -1);
        slow_fifo   = new fifo("slow_fifo", -1);
        fast_server = new sink("fast", "4");
        slow_server = new sink("slow", "1");
        split_fork  = new fork_dd("split_fork", 2, {0.8, 0.2});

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
    sc_report_handler::set_verbosity_level(SC_HIGH);
    recorder::set_output_dir("./outputs/fast-slow_path_out");

    Top top("top");
    trace t("fifo_trace", argv[1]);

    if (argc == 3) {
        sc_start(sc_time(atof(argv[2]), SC_SEC));
    } else {
        sc_start(sc_time(10000, SC_SEC));
    }
    sc_stop();

    // recorder::plot("fifo_occupancy.png", {"top.initiator_throughput", "top.fast_fifo_occupancy"});
    // recorder::plot("fifo_latency.png", {"top.initiator_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fast_fifo_occupancy", "top.initiator_latency"});

    return 0;
}
