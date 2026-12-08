#include "sink.h"
#include "fifo.h"
#include "source_mm.h"
#include "merge.h"
#include "noc_utils/router.h"
#include "route_modifier.h"
#include <cassert>

SC_MODULE(Top)
{
    source_mm          *initiator_1;
    source_mm          *initiator_2;
    route_modifier     *route_modifier_1;
    route_modifier     *route_modifier_2;
    fifo               *server_1_fifo;
    fifo               *server_2_fifo;
    sink               *server_1;
    sink               *server_2;
    router             *test_router;

    sc_core::sc_signal<bool> rst;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> full_1, full_2;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> router_full_1, router_full_2;

    SC_CTOR(Top)
    : full_1("full_1"), full_2("full_2")
    , router_full_1("router_full_1"), router_full_2("router_full_2") {

        // Instantiate components
        initiator_1     = new source_mm("initiator_1", "1");
        initiator_2     = new source_mm("initiator_2", "3");
        route_modifier_1 = new route_modifier("route_modifier_1", {{"top.test_router", 1}});
        route_modifier_2 = new route_modifier("route_modifier_2", {{"top.test_router", 0}});
        server_1_fifo   = new fifo("server_1_fifo", -1);
        server_2_fifo   = new fifo("server_2_fifo", -1);
        server_1        = new sink("server_1", "4");
        server_2        = new sink("server_2", "2");
        test_router     = new router("test_router", -1, {0, 1}, 2, 2);

        server_1_fifo->full(full_1);
        server_2_fifo->full(full_2);

        test_router->buffer_full[0](router_full_1);
        test_router->buffer_full[1](router_full_2);

        // Bind initiator socket to target socket
        initiator_1->socket.bind(route_modifier_1->target);
        initiator_2->socket.bind(route_modifier_2->target);
        route_modifier_1->initiator.bind(test_router->targets[0]);
        route_modifier_2->initiator.bind(test_router->targets[1]);
        test_router->initiators[0].bind(server_1_fifo->target);
        test_router->initiators[1].bind(server_2_fifo->target);
        server_1_fifo->initiator.bind(server_1->socket);
        server_2_fifo->initiator.bind(server_2->socket);
    }

    ~Top() {
        delete initiator_1;
        delete initiator_2;
        delete route_modifier_1;
        delete route_modifier_2;
        delete server_1_fifo;
        delete server_2_fifo;
        delete server_1;
        delete server_2;
        delete test_router;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_FULL);
    rapidq::set_output_dir("./outputs/router_test_out");
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));
    rapidq::initialize_graph("router_test", 1);

    Top top("top");

    if (argc == 2) {
        rapidq::run_simulation(sc_time(atof(argv[1]), SC_SEC));
    } else {
        rapidq::run_simulation(sc_time(10000, SC_SEC));
    }
    rapidq::create_graph();

    assert(recorder::get_recorder("top.server_1_throughput")->get_stat("count") > 0.0);
    assert(recorder::get_recorder("top.server_2_throughput")->get_stat("count") > 0.0);

    // recorder::plot("fifo_occupancy.png", {"top.initiator_throughput", "top.fast_fifo_occupancy"});
    // recorder::plot("fifo_latency.png", {"top.initiator_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fast_fifo_occupancy", "top.initiator_latency"});

    return 0;
}
