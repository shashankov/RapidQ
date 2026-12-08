#include "sink.h"
#include "fifo.h"
#include "source_mm.h"
#include "replicate.h"
#include <cassert>

SC_MODULE(Top)
{
    source_mm   *initiator;
    replicate   *replicator;
    fifo        *fifo_1;
    fifo        *fifo_2;
    sink        *target_1, *target_2;

    sc_core::sc_signal<bool> full_1, full_2;

    SC_CTOR(Top) {

        // Instantiate components
        initiator = new source_mm("initiator", "2", -1, 100000);
        replicator = new replicate("replicator", 2);
        fifo_1      = new fifo("fifo_1");
        fifo_2      = new fifo("fifo_2");
        target_1   = new sink("target_1", "4");
        target_2   = new sink("target_2", "4");

        fifo_1->full(full_1);
        fifo_2->full(full_2);

        // Bind initiator socket to target socket
        initiator->socket.bind(replicator->target);
        replicator->initiators.bind(fifo_1->target);
        replicator->initiators.bind(fifo_2->target);
        fifo_1->initiator.bind(target_1->socket);
        fifo_2->initiator.bind(target_2->socket);

        replicator->blocked_sockets[0](full_1);
        replicator->blocked_sockets[1](full_2);
    }

    ~Top() {
        delete initiator;
        delete replicator;
        delete fifo_1;
        delete fifo_2;
        delete target_1;
        delete target_2;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_LOW);
    rapidq::set_output_dir("./outputs/replicate_out");
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));

    Top top("top");
    rapidq::initialize_graph("replicate_test");

    if (argc == 2) {
        rapidq::run_simulation(sc_time(atof(argv[1]), SC_SEC));
    } else {
        rapidq::run_simulation(sc_time(10000, SC_SEC));
    }

    assert(recorder::get_recorder("top.target_1_throughput")->get_stat("count") > 0.0);
    assert(recorder::get_recorder("top.target_2_throughput")->get_stat("count") > 0.0);

    // recorder::plot("fifo_occupancy.png", {"top.initiator_inst_throughput"});
    // recorder::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
