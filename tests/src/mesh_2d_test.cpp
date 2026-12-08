#include "sink.h"
#include "fifo.h"
#include "source_mm.h"
#include "merge.h"
#include "noc_utils/mesh_2d.h"
#include "stochastic_route_modifier.h"
#include <cassert>

SC_MODULE(Top)
{
    source_mm          *initiator_0;
    source_mm          *initiator_1;
    source_mm          *initiator_2;
    source_mm          *initiator_3;

    stochastic_route_modifier     *route_modifier_0;
    stochastic_route_modifier     *route_modifier_1;
    stochastic_route_modifier     *route_modifier_2;
    stochastic_route_modifier     *route_modifier_3;

    mesh_2d        *noc;

    fifo               *server_0_fifo;
    fifo               *server_1_fifo;
    fifo               *server_2_fifo;
    fifo               *server_3_fifo;
    sink               *server_0;
    sink               *server_1;
    sink               *server_2;
    sink               *server_3;

    sc_core::sc_signal<bool> rst;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> full_1, full_2, full_3, full_4;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> noc_full_1, noc_full_2, noc_full_3, noc_full_4;

    SC_CTOR(Top)
    : full_1("full_1"), full_2("full_2") , full_3("full_3"), full_4("full_4")
    , noc_full_1("noc_full_1"), noc_full_2("noc_full_2")
    , noc_full_3("noc_full_3"), noc_full_4("noc_full_4") {

        // Instantiate components
        initiator_0     = new source_mm("initiator_0", "7.85");
        initiator_1     = new source_mm("initiator_1", "7.85");
        initiator_2     = new source_mm("initiator_2", "7.85");
        initiator_3     = new source_mm("initiator_3", "7.85");

        route_modifier_0 = new stochastic_route_modifier("route_modifier_0", "top.noc", {0, 1, 2, 3});
        route_modifier_1 = new stochastic_route_modifier("route_modifier_1", "top.noc", {0, 1, 2, 3});
        route_modifier_2 = new stochastic_route_modifier("route_modifier_2", "top.noc", {0, 1, 2, 3});
        route_modifier_3 = new stochastic_route_modifier("route_modifier_3", "top.noc", {0, 1, 2, 3});

        noc = new mesh_2d("noc", 2, 2, -1, 8);
        noc->buffer_full[0].bind(noc_full_1);
        noc->buffer_full[1].bind(noc_full_2);
        noc->buffer_full[2].bind(noc_full_3);
        noc->buffer_full[3].bind(noc_full_4);

        server_0_fifo   = new fifo("server_0_fifo", -1);
        server_1_fifo   = new fifo("server_1_fifo", -1);
        server_2_fifo   = new fifo("server_2_fifo", -1);
        server_3_fifo   = new fifo("server_3_fifo", -1);

        server_0        = new sink("server_0", "-1");
        server_1        = new sink("server_1", "-1");
        server_2        = new sink("server_2", "-1");
        server_3        = new sink("server_3", "-1");

        server_0_fifo->full(full_1);
        server_1_fifo->full(full_2);
        server_2_fifo->full(full_3);
        server_3_fifo->full(full_4);

        // Bind initiator socket to target socket
        initiator_0->socket.bind(route_modifier_0->target);
        initiator_1->socket.bind(route_modifier_1->target);
        initiator_2->socket.bind(route_modifier_2->target);
        initiator_3->socket.bind(route_modifier_3->target);

        route_modifier_0->initiator.bind(noc->targets[0]);
        route_modifier_1->initiator.bind(noc->targets[1]);
        route_modifier_2->initiator.bind(noc->targets[2]);
        route_modifier_3->initiator.bind(noc->targets[3]);

        noc->initiators[0].bind(server_0_fifo->target);
        noc->initiators[1].bind(server_1_fifo->target);
        noc->initiators[2].bind(server_2_fifo->target);
        noc->initiators[3].bind(server_3_fifo->target);

        server_0_fifo->initiator.bind(server_0->socket);
        server_1_fifo->initiator.bind(server_1->socket);
        server_2_fifo->initiator.bind(server_2->socket);
        server_3_fifo->initiator.bind(server_3->socket);
    }

    ~Top() {
        delete initiator_1;
        delete initiator_2;
        delete initiator_3;
        delete initiator_0;

        delete route_modifier_1;
        delete route_modifier_2;
        delete route_modifier_3;
        delete route_modifier_0;

        delete server_1_fifo;
        delete server_2_fifo;
        delete server_3_fifo;
        delete server_0_fifo;

        delete server_1;
        delete server_2;
        delete server_3;
        delete server_0;

        delete noc;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_NONE);
    rapidq::set_output_dir("./outputs/mesh_2d_test");
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));
    rapidq::initialize_graph("mesh_2d_test", 2);

    Top top("top");

    if (argc == 2) {
        rapidq::run_simulation(sc_time(atof(argv[1]), SC_SEC), 10, 1);
    } else {
        rapidq::run_simulation(sc_time(10000, SC_SEC));
    }
    rapidq::create_graph();

    for (int i = 0; i < 4; i++) {
        assert(recorder::get_recorder("top.server_" + std::to_string(i) + "_throughput")->get_stat("count") > 0.0);
    }

    return 0;
}
