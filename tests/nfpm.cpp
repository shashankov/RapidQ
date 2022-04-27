#include "sink.h"
#include "fifo.h"
#include "source.h"
#include "fork_overflow.h"

SC_MODULE(Top)
{
    source<512>             *initiator;
    fifo<512>               *nfpm_fifo;
    fifo<512>               *cpu_fifo;
    sink<512>               *nfpm;
    sink<512>               *cpu;
    fork_overflow<512, 2>   *nfpm_fork;

    sc_core::sc_clock *clk;

    sc_core::sc_signal<bool> rst;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> nfpm_full, cpu_full;

    SC_CTOR(Top)
    : nfpm_full("nfpm_full"), cpu_full("cpu_full") {
        clk = new sc_core::sc_clock("clk", 4, sc_core::SC_NS);

        // Instantiate components
        initiator   = new source<512>("initiator", 10E9);
        nfpm_fifo   = new fifo<512>("nfpm_fifo", 40);
        cpu_fifo    = new fifo<512>("cpu_fifo");
        nfpm        = new sink<512>("nfpm", 15E9);
        cpu         = new sink<512>("cpu", 1E9);
        nfpm_fork   = new fork_overflow<512, 2>("nfpm_fork");

        initiator->clk_in(*clk);
        nfpm->clk_in(*clk);
        cpu->clk_in(*clk);

        initiator->rst_in(rst);
        nfpm->rst_in(rst);
        cpu->rst_in(rst);

        nfpm_fifo->full(nfpm_full);
        cpu_fifo->full(cpu_full);
        nfpm_fork->blocked_sockets[0](nfpm_full);
        nfpm_fork->blocked_sockets[1](cpu_full);

        // Bind initiator socket to target socket
        initiator->socket.bind(nfpm_fork->target);
        nfpm_fork->initiators[0].bind(nfpm_fifo->target);
        nfpm_fork->initiators[1].bind(cpu_fifo->target);
        nfpm_fifo->initiator.bind(nfpm->socket);
        cpu_fifo->initiator.bind(cpu->socket);
    }
};

int sc_main(int argc, char* argv[]) {
    sc_report_handler::set_verbosity_level(SC_MEDIUM);
    recorder::set_output_dir("./nfpm_out");

    Top top("top");
    trace t("src_trace", "src.tr");

    if (argc == 2) {
        sc_start(sc_time(atof(argv[1]), SC_US));
    } else {
        sc_start(sc_time(10, SC_US));
    }

    recorder::plot("fifo_occupancy.png", {"top.initiator_throughput", "top.nfpm_fifo_occupancy"});
    recorder::plot("fifo_latency.png", {"top.initiator_throughput", "top.initiator_latency"});
    recorder::plot("fifo_out.png", {"top.nfpm_fifo_occupancy", "top.initiator_latency"});

    return 0;
}
