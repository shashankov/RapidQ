#include "sink.h"
#include "server.h"
#include "fifo.h"
#include "source_mm.h"
#include "fork_dd.h"
#include "merge.h"
#include "route_modifier.h"
#include <cassert>

SC_MODULE(Top)
{
    source_mm          *initiator;
    route_modifier     *modifier;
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
        initiator   = new source_mm("initiator", "1");
        modifier    = new route_modifier("modifier", {{"top.split_fork", 0}});
        fast_fifo   = new fifo("fast_fifo", -1);
        slow_fifo   = new fifo("slow_fifo", -1);
        fast_server = new sink("fast", "2");
        slow_server = new sink("slow", "0.7");
        split_fork  = new fork_dd("split_fork", 2, {0.5, 0.5});

        fast_fifo->full(fast_full);
        slow_fifo->full(slow_full);
        split_fork->blocked_sockets[0](fast_full);
        split_fork->blocked_sockets[1](slow_full);

        // Bind initiator socket to target socket
        initiator->socket.bind(modifier->target);
        modifier->initiator.bind(split_fork->target);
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
        delete modifier;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_HIGH);
    rapidq::set_output_dir("./outputs/route_modifier_test_out");
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));

    Top top("top");
    rapidq::initialize_graph("route_modifier_test");
    // trace t("fifo_trace", argv[1]);

    if (argc == 2) {
        rapidq::run_simulation(sc_time(atof(argv[1]), SC_SEC));
    } else {
        rapidq::run_simulation(sc_time(10000, SC_SEC));
    }
    rapidq::create_graph();

    assert(recorder::get_recorder("top.split_fork_fork_counter_0")->get_stat("count") > 0.0);
    assert(recorder::get_recorder("top.split_fork_fork_counter_1")->get_stat("count") == 0.0);

    // recorder::plot("fifo_occupancy.png", {"top.initiator_throughput", "top.fast_fifo_occupancy"});
    // recorder::plot("fifo_latency.png", {"top.initiator_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fast_fifo_occupancy", "top.initiator_latency"});

    return 0;
}
