#include "sink.h"
#include "fifo.h"
#include "source_mm.h"
#include "fusion_server.h"
#include <cassert>

SC_MODULE(Top)
{
    source_mm   *initiator_1, *initiator_2;
    fifo        *fifo_1;
    fifo        *fifo_2;
    fusion_server *processor;
    sink        *target;

    sc_core::sc_signal<bool> full_1, full_2;

    SC_CTOR(Top) {

        // Instantiate components
        initiator_1 = new source_mm("initiator_1", "2", -1, 100000);
        initiator_2 = new source_mm("initiator_2", "2", -1, 100000);
        fifo_1      = new fifo("fifo_1");
        fifo_2      = new fifo("fifo_2");
        processor   = new fusion_server("server", "40");
        target      = new sink("target", "-1");

        fifo_1->full(full_1);
        fifo_2->full(full_2);

        // Bind initiator socket to target socket
        initiator_1->socket.bind(fifo_1->target);
        initiator_2->socket.bind(fifo_2->target);
        fifo_1->initiator.bind(processor->targets);
        fifo_2->initiator.bind(processor->targets);
        processor->initiator.bind(target->socket);
    }

    ~Top() {
        delete initiator_1;
        delete initiator_2;
        delete fifo_1;
        delete fifo_2;
        delete processor;
        delete target;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_FULL);
    rapidq::set_output_dir("./outputs/fusion_server_out");
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));

    Top top("top");
    rapidq::initialize_graph("fusion_server_test");

    if (argc == 2) {
        rapidq::run_simulation(sc_time(atof(argv[1]), SC_SEC));
    } else {
        rapidq::run_simulation(sc_time(10000, SC_SEC));
    }

    assert(recorder::get_recorder("top.server_throughput")->get_stat("count") > 0.0);
    assert(recorder::get_recorder("top.server_utilization")->get_stat("time average") > 0.0);
    assert(recorder::get_recorder("top.target_throughput")->get_stat("count") > 0.0);

    // recorder::plot("fifo_occupancy.png", {"top.initiator_inst_throughput"});
    // recorder::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
