#include "sink.h"
#include "fifo.h"
#include "source_mm.h"
#include "pipelined_server.h"
#include "socket_monitor.h"
#include <cassert>

SC_MODULE(Top)
{
    source_mm   *initiator;
    fifo        *fifo_1;
    pipelined_server      *processor_1;
    fifo        *fifo_2;
    pipelined_server      *processor_2;
    sink        *target;

    sc_core::sc_signal<bool> full_1, full_2;

    SC_CTOR(Top) {

        // Instantiate components
        initiator   = new source_mm("initiator", "2", 10, 100000);
        fifo_1      = new fifo("fifo_1");
        processor_1 = new pipelined_server("server_1", 1, "4");
        fifo_2      = new fifo("fifo_2");
        processor_2 = new pipelined_server("server_2", 1, "4");
        target      = new sink("target", "-1");

        fifo_1->full(full_1);
        fifo_2->full(full_2);

        // Bind initiator socket to target socket
        initiator->socket.bind(fifo_1->target);
        fifo_1->initiator.bind(processor_1->target);
        processor_1->initiator.bind(fifo_2->target);
        fifo_2->initiator.bind(processor_2->target);
        processor_2->initiator.bind(target->socket);
    }

    ~Top() {
        delete initiator;
        delete fifo_1;
        delete processor_1;
        delete fifo_2;
        delete processor_2;
        delete target;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_DEBUG);
    rapidq::set_output_dir("./outputs/pipelined_server_out");
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));

    Top top("top");
    rapidq::initialize_graph("piplined_server_test");

    if (argc == 2) {
        rapidq::run_simulation(sc_time(atof(argv[1]), SC_SEC));
    } else {
        rapidq::run_simulation(sc_time(10000, SC_SEC));
    }

    assert(recorder::get_recorder("top.server_1_throughput")->get_stat("count") == 10.0);
    assert(recorder::get_recorder("top.server_2_throughput")->get_stat("count") == 10.0);
    assert(recorder::get_recorder("top.target_throughput")->get_stat("count") == 10.0);
    assert(recorder::get_recorder("top.server_1_utilization")->get_stat("time average") > 0.0);
    assert(recorder::get_recorder("top.server_2_utilization")->get_stat("time average") > 0.0);

    // recorder::plot("fifo_occupancy.png", {"top.initiator_inst_throughput"});
    // recorder::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
