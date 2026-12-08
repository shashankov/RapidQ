#include "sink.h"
#include "fifo.h"
#include "source_mm.h"
#include "parallel_server.h"
#include "server.h"
#include "merge.h"
#include "fork_overflow.h"

SC_MODULE(Top)
{
    source_mm           *initiator_1;
    fifo                *fifo_1;
    parallel_server     *processor_1;
    sink                *target_1;

    source_mm           *initiator_2;
    fifo                *fifo_2;
    fork_overflow       *processor_fork;
    server              *processor_2;
    server              *processor_3;
    merge               *processor_merge;
    sink                *target_2;

    sc_core::sc_signal<bool> full_1, full_2;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> busy_1, busy_2;//, full_2;

    SC_CTOR(Top)
    : full_1("full_1")
    , full_2("full_2")
    , busy_1("busy_1")
    , busy_2("busy_2") {

        // Instantiate components
        initiator_1 = new source_mm("initiator_1", "3", -1, 100);
        fifo_1      = new fifo("fifo_1");
        processor_1 = new parallel_server("server_1", "2", 2);
        target_1    = new sink("target_1", "-1");

        initiator_2 = new source_mm("initiator_2", "3", -1, 100);
        fifo_2      = new fifo("fifo_2");
        processor_fork = new fork_overflow("fork_overflow", 2);
        processor_2 = new server("server_2", "2");
        processor_3 = new server("server_3", "2");
        processor_merge = new merge("merge");
        target_2    = new sink("target_2", "-1");

        fifo_1->full(full_1);
        fifo_2->full(full_2);
        processor_2->busy(busy_1);
        processor_3->busy(busy_2);
        processor_fork->blocked_sockets[0](busy_1);
        processor_fork->blocked_sockets[1](busy_2);

        // Bind initiator socket to target socket
        initiator_1->socket.bind(fifo_1->target);
        fifo_1->initiator.bind(processor_1->target);
        processor_1->initiator.bind(target_1->socket);

        initiator_2->socket.bind(fifo_2->target);
        fifo_2->initiator.bind(processor_fork->target);
        processor_fork->initiators.bind(processor_2->target);
        processor_fork->initiators.bind(processor_3->target);
        processor_2->initiator.bind(processor_merge->targets);
        processor_3->initiator.bind(processor_merge->targets);
        processor_merge->initiator.bind(target_2->socket);
    }

    ~Top() {
        delete initiator_1;
        delete fifo_1;
        delete processor_1;
        delete target_1;

        delete initiator_2;
        delete fifo_2;
        delete processor_fork;
        delete processor_2;
        delete processor_3;
        delete processor_merge;
        delete target_2;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_MEDIUM);
    rapidq::set_output_dir("./outputs/parallel_server_out");
    sc_set_time_resolution(10, SC_US);
    rapidq::set_global_seed(time(NULL));

    Top top("top");
    rapidq::initialize_graph("parallel_server_test");

    if (argc == 2) {
        rapidq::run_simulation(sc_time(atof(argv[1]), SC_SEC));
    } else {
        rapidq::run_simulation(sc_time(100000, SC_SEC));
    }
    rapidq::create_graph();

    // recorder::plot("fifo_occupancy.png", {"top.initiator_inst_throughput"});
    // recorder::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
