#include "sink.h"
#include "fifo.h"
#include "source.h"
#include "fork_overflow.h"
#include <cassert>

SC_MODULE(Top)
{
    source             *initiator;
    fifo               *nfpm_fifo;
    fifo               *cpu_fifo;
    sink               *nfpm;
    sink               *cpu;
    fork_overflow      *nfpm_fork;

    sc_core::sc_signal<bool> rst;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> nfpm_full, cpu_full;

    SC_CTOR(Top)
    : nfpm_full("nfpm_full"), cpu_full("cpu_full") {

        // Instantiate components
        initiator   = new source("initiator", 10E7);
        nfpm_fifo   = new fifo("nfpm_fifo", 40);
        cpu_fifo    = new fifo("cpu_fifo");
        nfpm        = new sink("nfpm", "15E7");
        cpu         = new sink("cpu", "1E7");
        nfpm_fork   = new fork_overflow("nfpm_fork");

        nfpm_fifo->full(nfpm_full);
        cpu_fifo->full(cpu_full);
        nfpm_fork->blocked_sockets[0](nfpm_full);
        nfpm_fork->blocked_sockets[1](cpu_full);

        // Bind initiator socket to target socket
        initiator->socket.bind(nfpm_fork->target);
        nfpm_fork->initiators.bind(nfpm_fifo->target);
        nfpm_fork->initiators.bind(cpu_fifo->target);
        nfpm_fifo->initiator.bind(nfpm->socket);
        cpu_fifo->initiator.bind(cpu->socket);
    }

    ~Top() {
        delete initiator;
        delete nfpm_fifo;
        delete cpu_fifo;
        delete nfpm;
        delete cpu;
        delete nfpm_fork;
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_FULL);
    rapidq::set_output_dir("./outputs/nfpm_out");
    sc_set_time_resolution(100, SC_PS);
    rapidq::set_global_seed(time(NULL));

    Top top("top");
    trace t("src_trace", "traces/src.trc");

    rapidq::initialize_graph("nfpm");
    if (argc == 2) {
        rapidq::run_simulation(sc_time(atof(argv[1]), SC_US));
    } else {
        rapidq::run_simulation(sc_time(10, SC_US));
    }
    rapidq::create_graph();

    assert(recorder::get_recorder("top.nfpm_throughput")->get_stat("count") +
           recorder::get_recorder("top.cpu_throughput")->get_stat("count") > 0.0);

    assert(rapidq::plot("fifo_occupancy.png", {"top.initiator_inst_throughput", "top.nfpm_fifo_occupancy"}) == 0);
    assert(rapidq::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"}) == 0);
    assert(rapidq::plot("fifo_out.png", {"top.nfpm_fifo_occupancy", "top.initiator_latency"}) == 0);

    return 0;
}
