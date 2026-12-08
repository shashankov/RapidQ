#include "source_trace.h"
#include "fifo.h"
#include "fifo_flit.h"
#include "server.h"
#include "server_flit.h"
#include "replicate.h"
#include "fusion_server.h"
#include "fork_dd.h"
#include "fork_overflow.h"
#include "merge.h"
#include "sink.h"

class pigasus_source: public source_trace {
public:
    pigasus_source(sc_core::sc_module_name name, std::string filename,
        bool is_open_system, unsigned int avg_window = 10)
        : source_trace(name, filename, is_open_system, avg_window) {}

    void process_packet(std::unordered_map<std::string, double> packet_data,
        std::unordered_map<std::string, double> &module_params) {
        module_params["top.initiator"] = packet_data["packet_size"] * 64 / 256.0;

        module_params["top.fpm_flit_fifo"] = packet_data["packet_size"] * 64 / 256;
        module_params["top.fpm_flit_server"] = packet_data["packet_size"] * 64 / 256;

        for (int i = 0; i < 8; i++) {
            module_params["top.fpm_len_fifo_" + std::to_string(i)] = packet_data["sm_rules_" + std::to_string(i)];
            module_params["top.fpm_len_rule_server_" + std::to_string(i)] = packet_data["sm_rules_" + std::to_string(i)];
        }

        module_params["top.fpm2pg_fork"] = (packet_data["sm_rules"] == 0) ? 0 : 1;

        module_params["top.pg_rule_fifo"] = packet_data["sm_rules"] / 4;
        module_params["top.pg_rule_server"] = packet_data["sm_rules"] / 4;

        module_params["top.pg2nfpm_fork"] = (packet_data["pg_rules"] == 0) ? 0 : 1;

        module_params["top.nfpm_flit_fifo"] = packet_data["packet_size"] * 64 / 128;
        module_params["top.nfpm_flit_server"] = packet_data["packet_size"] * 64 / 128;
        module_params["top.nfpm_rule_fifo"] = packet_data["pg_rules"] / 2;
        module_params["top.nfpm_rule_server"] = packet_data["pg_rules"] / 2;

        module_params["top.nfpm2cpu_fork"] = (packet_data["nf_rules"] == 0) ? 0 : 1;

        module_params["top.cpu_fifo"] = packet_data["packet_size"] * 64 / 256;
    }
};

std::string trace_file_name = "trace.txt"; // Example trace file name

SC_MODULE(Top)
{
    pigasus_source  *initiator;                 // Network Source

    replicate       *fpm_pkt_replicate;         // Send packet flits directly to the NFPM

    fifo_flit       *fpm_flit_fifo;             // FIFO for packet flits before the FPM
    server_flit     *fpm_flit_server;           // Server for packet flits at the FPM

    replicate       *fpm_len_replicate;         // Replicate the packet rules for Compacter

    fifo_flit       *fpm_len_fifo[8];           // FIFO for rules before the FPM Compacter
    server_flit     *fpm_compacter_server[8];   // Server modeling the compacters

    fusion_server   *fpm_len_fuse;              // Fusion server for the FPM length channels

    fifo_flit       *fpm_downshift_fifo;        // FIFO for the FPM downshift channel
    server_flit     *fpm_downshift_server;      // Server for the FPM downshift channel

    fork_dd         *fpm2pg_fork;               // Fork for the FPM to PG channel
    sink            *fpm_sink;                  // Sink for the FPM to PG channel

    fifo_flit       *pg_rule_fifo;              // FIFO for the PG rules
    server_flit     *pg_rule_server;            // This models a potential compaction stage for a smaller PG module

    fork_dd         *pg2nfpm_fork;              // Fork for the PG to NFPM channel
    sink            *pg_sink;                   // Sink for the PG to NFPM channel

    fifo_flit       *fpm_bypass_flit_fifo;      // FIFO for the flits to bypass the FPM
    server_flit     *fpm_bypass_rate_server;    // Server for the bypass flits rate limit

    fork_dd         *fpm_bypass2nfpm_fork;      // Fork for the bypass to NFPM channel
    sink            *fpm_bypass_sink;           // Sink for the bypass to NFPM channel

    fusion_server   *nfpm_pkt_fuse;             // Fusion server for merging rules and flits packets

    fifo_flit       *nfpm_in_fifo;              // FIFO in front of the NFPM

    replicate       *nfpm_pkt_replicate;        // Replicate packets to flit, rule and CPU channels

    fifo_flit       *nfpm_flit_fifo;            // FIFO for the NFPM flits
    server_flit     *nfpm_flit_server;          // Server for the NFPM flits

    fifo_flit       *nfpm_rule_fifo;            // FIFO for the NFPM rules
    fifo_flit       *nfpm_fingerprint_fifo;     // FIFO for the NFPM fingerprints
    fusion_server   *nfpm_rule_fuse;            // Fusion server for the NFPM rules

    server_flit     *nfpm_rule_server;          // Server for the NFPM rules

    fifo_flit       *nfpm_bypass_fifo;          // Fifo for the NFPM bypass channel
    server_flit     *nfpm_bypass_rate_server;   // Server for the NFPM bypass channel
    fusion_server   *nfpm_bypass_fuse;          // Fusion server for the NFPM bypass channel

    fork_dd         *nfpm2cpu_fork;             // Fork for the NFPM to CPU channel
    sink            *nfpm_sink;                 // Sink for the NFPM to CPU channel

    fifo            *cpu_fifo;                  // FIFO for the CPU channel
    sink            *cpu_sink;                  // Sink for the CPU channel

    // Full FIFO signals
    sc_core::sc_signal<bool, SC_MANY_WRITERS> fpm_flit_full;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> fpm_bypass_flit_full;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> fpm_len_full[8];
    sc_core::sc_signal<bool, SC_MANY_WRITERS> fpm_sink_full;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> pg_rule_full;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> pg_sink_full;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> nfpm_in_full;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> fpm_bypass_sink_full;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> nfpm_flit_full;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> nfpm_rule_full;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> nfpm_bypass_full;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> nfpm_fingerprint_full;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> nfpm_sink_full;
    sc_core::sc_signal<bool, SC_MANY_WRITERS> cpu_full;

    typedef Top SC_CURRENT_USER_MODULE;
    Top(::sc_core::sc_module_name name, std::vector<int> fifo_sizes) {
        // Instantiate components
        initiator   = new pigasus_source("initiator", trace_file_name, false);

        fpm_pkt_replicate = new replicate("fpm_pkt_replicate", 2);

        fpm_flit_fifo = new fifo_flit("fpm_flit_fifo", 1024, 0);
        fpm_flit_server = new server_flit("fpm_flit_server");

        fpm_len_replicate = new replicate("fpm_len_replicate", 8);
        for (int i = 0; i < 8; i++) {
            fpm_len_fifo[i] = new fifo_flit(("fpm_len_fifo_" + std::to_string(i)).c_str(), 16, 0);
            fpm_compacter_server[i] = new server_flit(("fpm_compacter_server_" + std::to_string(i)).c_str());
        }

        fpm_len_fuse = new fusion_server("fpm_len_fuse", "-1", {1, 1, 1, 1, 1, 1, 1, 1});

        fpm_downshift_fifo = new fifo_flit("fpm_downshift_fifo", 16, 0);
        fpm_downshift_server = new server_flit("fpm_downshift_server");

        fpm2pg_fork = new fork_dd("fpm2pg_fork", 2, {0.5, 0.5});
        fpm_sink = new sink("fpm_sink", "-1");

        pg_rule_fifo = new fifo_flit("pg_rule_fifo", 16, 0);
        pg_rule_server = new server_flit("pg_rule_server");

        pg2nfpm_fork = new fork_dd("pg2nfpm_fork", 2, {0.5, 0.5});
        pg_sink = new sink("pg_sink", "-1");

        fpm_bypass_flit_fifo = new fifo_flit("fpm_bypass_flit_fifo", 2048, 0);
        fpm_bypass_rate_server = new server_flit("fpm_bypass_rate_server");

        fpm_bypass2nfpm_fork = new fork_dd("fpm_bypass2nfpm_fork", 2, {0.5, 0.5});
        fpm_bypass_sink = new sink("fpm_bypass_sink", "-1");

        nfpm_pkt_fuse = new fusion_server("nfpm_pkt_fuse", "-1", {1, 1});
        nfpm_in_fifo = new fifo_flit("nfpm_in_fifo", 1024, 0);

        nfpm_pkt_replicate = new replicate("nfpm_pkt_replicate", 3);

        nfpm_flit_fifo = new fifo_flit("nfpm_flit_fifo", 16, 0);
        nfpm_flit_server = new server_flit("nfpm_flit_server");

        nfpm_rule_fifo = new fifo_flit("nfpm_rule_fifo", 16, 0);
        nfpm_fingerprint_fifo = new fifo_flit("nfpm_fingerprint_fifo", 16, 0);
        nfpm_rule_fuse = new fusion_server("nfpm_rule_fuse", "-1", {1, 1});

        nfpm_rule_server = new server_flit("nfpm_rule_server");

        nfpm_bypass_fifo = new fifo_flit("nfpm_bypass_fifo", 16, 0);
        nfpm_bypass_rate_server = new server_flit("nfpm_bypass_rate_server");
        nfpm_bypass_fuse = new fusion_server("nfpm_bypass_fuse", "-1", {1, 1});

        nfpm2cpu_fork = new fork_dd("nfpm2cpu_fork", 2, {0.5, 0.5});
        nfpm_sink = new sink("nfpm_sink", "-1");

        cpu_fifo = new fifo("cpu_fifo", -1, 0);
        cpu_sink = new sink("cpu_sink", "-1");

        // Bind sockets
        initiator->socket.bind(fpm_pkt_replicate->target);

        fpm_pkt_replicate->initiators.bind(fpm_flit_fifo->target);
        fpm_pkt_replicate->blocked_sockets[0](fpm_flit_full);
        fpm_pkt_replicate->initiators.bind(fpm_bypass_flit_fifo->target);
        fpm_pkt_replicate->blocked_sockets[1](fpm_bypass_flit_full);

        fpm_flit_fifo->full.bind(fpm_flit_full);
        fpm_flit_fifo->initiator.bind(fpm_flit_server->target);

        fpm_flit_server->initiator.bind(fpm_len_replicate->target);

        for (int i = 0; i < 8; i++) {
            fpm_len_replicate->initiators.bind(fpm_len_fifo[i]->target);
            fpm_len_replicate->blocked_sockets[i](fpm_len_full[i]);

            fpm_len_fifo[i]->full.bind(fpm_len_full[i]);
            fpm_len_fifo[i]->initiator.bind(fpm_compacter_server[i]->target);
            fpm_compacter_server[i]->initiator.bind(fpm_len_fuse->targets);
        }

        fpm_len_fuse->initiator.bind(fpm2pg_fork->target);
        fpm2pg_fork->initiators.bind(fpm_sink->socket);
        fpm2pg_fork->initiators.bind(pg_rule_fifo->target);
        fpm2pg_fork->blocked_sockets[0](fpm_sink_full);
        fpm2pg_fork->blocked_sockets[1](pg_rule_full);
        fpm_sink_full = false;

        pg_rule_fifo->full.bind(pg_rule_full);
        pg_rule_fifo->initiator.bind(pg_rule_server->target);
        pg_rule_server->initiator.bind(pg2nfpm_fork->target);

        pg2nfpm_fork->initiators.bind(pg_sink->socket);
        pg2nfpm_fork->initiators.bind(nfpm_pkt_fuse->targets);
        pg2nfpm_fork->blocked_sockets[0](pg_sink_full);
        pg2nfpm_fork->blocked_sockets[1](nfpm_in_full);
        pg_sink_full = false;

        fpm_bypass_flit_fifo->full.bind(fpm_bypass_flit_full);
        fpm_bypass_flit_fifo->initiator.bind(fpm_bypass_rate_server->target);
        fpm_bypass_rate_server->initiator.bind(fpm_bypass2nfpm_fork->target);
        fpm_bypass2nfpm_fork->initiators.bind(fpm_bypass_sink->socket);
        fpm_bypass2nfpm_fork->initiators.bind(nfpm_pkt_fuse->targets);
        fpm_bypass2nfpm_fork->blocked_sockets[0](fpm_bypass_sink_full);
        fpm_bypass2nfpm_fork->blocked_sockets[1](nfpm_in_full);
        fpm_bypass_sink_full = false;

        nfpm_pkt_fuse->initiator.bind(nfpm_in_fifo->target);
        nfpm_in_fifo->full.bind(nfpm_in_full);
        nfpm_in_fifo->initiator.bind(nfpm_pkt_replicate->target);

        nfpm_pkt_replicate->initiators.bind(nfpm_flit_fifo->target);
        nfpm_pkt_replicate->initiators.bind(nfpm_rule_fifo->target);
        nfpm_pkt_replicate->initiators.bind(nfpm_bypass_fifo->target);
        nfpm_pkt_replicate->blocked_sockets[0](nfpm_flit_full);
        nfpm_pkt_replicate->blocked_sockets[1](nfpm_rule_full);
        nfpm_pkt_replicate->blocked_sockets[2](nfpm_bypass_full);

        nfpm_flit_fifo->full.bind(nfpm_flit_full);
        nfpm_flit_fifo->initiator.bind(nfpm_flit_server->target);
        nfpm_flit_server->initiator.bind(nfpm_fingerprint_fifo->target);

        nfpm_fingerprint_fifo->full.bind(nfpm_fingerprint_full);
        nfpm_fingerprint_fifo->initiator.bind(nfpm_rule_fuse->targets);
        nfpm_rule_fuse->initiator.bind(nfpm_rule_fifo->target);

        nfpm_rule_fifo->full.bind(nfpm_rule_full);
        nfpm_rule_fifo->initiator.bind(nfpm_rule_server->target);
        nfpm_rule_server->initiator.bind(nfpm_bypass_fuse->targets);

        nfpm_bypass_fifo->full.bind(nfpm_bypass_full);
        nfpm_bypass_fifo->initiator.bind(nfpm_bypass_rate_server->target);
        nfpm_bypass_rate_server->initiator.bind(nfpm_bypass_fuse->targets);

        nfpm_bypass_fuse->initiator.bind(nfpm2cpu_fork->target);
        nfpm2cpu_fork->initiators.bind(nfpm_sink->socket);
        nfpm2cpu_fork->initiators.bind(cpu_fifo->target);
        nfpm2cpu_fork->blocked_sockets[0](nfpm_sink_full);
        nfpm2cpu_fork->blocked_sockets[1](cpu_full);
        nfpm_sink_full = false;

        cpu_fifo->full.bind(cpu_full);
        cpu_fifo->initiator.bind(cpu_sink->socket);
    }

    ~Top() {
        delete initiator;

        delete fpm_pkt_replicate;

        delete fpm_flit_fifo;
        delete fpm_flit_server;

        delete fpm_len_replicate;
        for (int i = 0; i < 8; i++) {
            delete fpm_len_fifo[i];
            delete fpm_compacter_server[i];
        }
        delete fpm_len_fuse;

        delete fpm_downshift_fifo;
        delete fpm_downshift_server;

        delete fpm2pg_fork;
        delete fpm_sink;

        delete pg_rule_fifo;
        delete pg_rule_server;

        delete pg2nfpm_fork;
        delete pg_sink;

        delete fpm_bypass_flit_fifo;
        delete fpm_bypass_rate_server;

        delete fpm_bypass2nfpm_fork;
        delete fpm_bypass_sink;

        delete nfpm_pkt_fuse;
        delete nfpm_in_fifo;

        delete nfpm_pkt_replicate;

        delete nfpm_flit_fifo;
        delete nfpm_flit_server;

        delete nfpm_rule_fifo;
        delete nfpm_fingerprint_fifo;
        delete nfpm_rule_fuse;

        delete nfpm_rule_server;

        delete nfpm_bypass_fifo;
        delete nfpm_bypass_rate_server;
        delete nfpm_bypass_fuse;

        delete nfpm2cpu_fork;
        delete nfpm_sink;

        delete cpu_fifo;
    }
};

int main() {

}
