#include "dummy_sink.h"
#include "dummy_source.h"

#include "sink.h"
#include "fifo.h"
#include "source_mm.h"
#include "merge.h"
#include "noc_utils/mesh_2d.h"
#include "route_modifier.h"

#define DIM 4
unsigned pos[4] = {0, 1, 2, 3};

SC_MODULE(Top)
{
    source_mm           *mod_0;
    server              *mod_1;
    server              *mod_2;
    sink                *mod_3;

    route_modifier      *route_modifier_0;
    route_modifier      *route_modifier_1;
    route_modifier      *route_modifier_2;

    mesh_2d             *noc;

    fifo                *mod_1_fifo;
    fifo                *mod_2_fifo;
    fifo                *mod_3_fifo;

    sc_vector<dummy_sink>   dummy_sinks;
    sc_vector<dummy_source> dummy_sources;

    sc_core::sc_signal<bool> rst;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> full_1, full_2, full_3;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> *noc_full;

    SC_CTOR(Top)
    : dummy_sinks("dummy_sink", DIM * DIM)
    , dummy_sources("dummy_source", DIM * DIM)
    , full_1("full_1"), full_2("full_2") , full_3("full_3")
    , noc_full(new sc_core::sc_signal<bool, SC_MANY_WRITERS>[DIM * DIM]) {

        // Instantiate components
        mod_0     = new source_mm   ("mod_0", "1");
        mod_1     = new server      ("mod_1", "8");
        mod_2     = new server      ("mod_2", "8");
        mod_3     = new sink        ("mod_3", "8");

        route_modifier_0 = new route_modifier("route_modifier_0", {{"top.noc", pos[1]}});
        route_modifier_1 = new route_modifier("route_modifier_1", {{"top.noc", pos[2]}});
        route_modifier_2 = new route_modifier("route_modifier_2", {{"top.noc", pos[3]}});

        noc = new mesh_2d("noc", DIM, DIM, -1, 4);
        for (int i = 0; i < DIM * DIM; i++) {
            noc->buffer_full[i].bind(noc_full[i]);
        }

        mod_1_fifo   = new fifo("mod_1_fifo", -1);
        mod_2_fifo   = new fifo("mod_2_fifo", -1);
        mod_3_fifo   = new fifo("mod_3_fifo", -1);

        mod_1_fifo->full(full_1);
        mod_2_fifo->full(full_2);
        mod_3_fifo->full(full_3);

        // Bind sockets
        mod_0->socket.bind(route_modifier_0->target);
        mod_1->initiator.bind(route_modifier_1->target);
        mod_2->initiator.bind(route_modifier_2->target);

        route_modifier_0->initiator.bind(noc->targets[pos[0]]);
        route_modifier_1->initiator.bind(noc->targets[pos[1]]);
        route_modifier_2->initiator.bind(noc->targets[pos[2]]);

        noc->initiators[pos[1]].bind(mod_1_fifo->target);
        noc->initiators[pos[2]].bind(mod_2_fifo->target);
        noc->initiators[pos[3]].bind(mod_3_fifo->target);

        mod_1_fifo->initiator.bind(mod_1->target);
        mod_2_fifo->initiator.bind(mod_2->target);
        mod_3_fifo->initiator.bind(mod_3->socket);

        dummy_sources[pos[0]].socket.bind(dummy_sinks[pos[3]].socket);
        for (unsigned i = 0; i < DIM * DIM; i++) {
            if (i == pos[0]) {
                noc->initiators[i].bind(dummy_sinks[i].socket);
            } else if (i == pos[1] || i == pos[2]) {
                dummy_sources[i].socket.bind(dummy_sinks[i].socket);
            } else if (i == pos[3]) {
                dummy_sources[i].socket.bind(noc->targets[i]);
            } else {
                dummy_sources[i].socket.bind(noc->targets[i]);
                noc->initiators[i].bind(dummy_sinks[i].socket);
            }
        }
    }

    ~Top() {
        delete mod_0;
        delete mod_1;
        delete mod_2;
        delete mod_3;

        delete route_modifier_0;
        delete route_modifier_1;
        delete route_modifier_2;

        delete mod_1_fifo;
        delete mod_2_fifo;
        delete mod_3_fifo;

        delete noc;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_LOW);
    rapidq::set_output_dir("./outputs/mesh_placement_linear");
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));
    rapidq::initialize_graph("mesh_placement_linear", 2);

    if (argc != 6) {
        std::cout << "Usage: " << argv[0] << " <simulation time> pos[0] pos[1] pos[2] pos[3]" << std::endl;
        return 1;
    }

    for (int i = 0; i < 4; i++) {
        pos[i] = atoi(argv[i + 2]);
    }

    Top top("top");
    rapidq::run_simulation(sc_time(atof(argv[1]), SC_SEC), 20, 1);
    rapidq::create_graph();

    return 0;
}
