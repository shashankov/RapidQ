#include "source_trace.h"
#include "fifo_flit.h"
#include "server_flit.h"
#include "replicate.h"
#include "fusion_server.h"
#include "fork_dd.h"
#include "fork_overflow.h"
#include "merge.h"
#include "sink.h"
#include "passthrough.h"

// Abstract class for a stage in the pipeline
class stage: public faas_module {
protected:
    int num_initiators, num_targets;

    sc_core::sc_signal<bool, SC_MANY_WRITERS> *full;
    sc_core::sc_in<bool> **full_in;
public:
    stage(::sc_core::sc_module_name name, int num_initiators, int num_targets) : faas_module(name),
        num_initiators(num_initiators), num_targets(num_targets),
        initiators("initiators", num_initiators), targets("targets", num_targets) {
        if (num_initiators > 0) {
            full_in = new sc_core::sc_in<bool>*[num_initiators];
        }
        if (num_targets > 0) {
            full = new sc_core::sc_signal<bool, SC_MANY_WRITERS>[num_targets];
        }
    }

    sc_signal<bool, SC_MANY_WRITERS> &get_full(int target_id = 0) {
        return full[target_id];
    }

    void bind_full(sc_core::sc_signal<bool, SC_MANY_WRITERS> &full, int initiator_id = 0) {
        if (full_in[initiator_id] == nullptr) {
            SC_REPORT_ERROR("stage", "full_out not initialized");
        }
        full_in[initiator_id]->bind(full);
    }

    sc_vector<faas_initiator_socket<>> initiators;
    sc_vector<faas_target_socket<>> targets;
};

class fpm_flit: public stage {
    fifo_flit        *fpm_flit_fifo;
    server_flit      *fpm_flit_server;

public:
    fpm_flit(::sc_core::sc_module_name name) : stage(name, 1, 1) {
        fpm_flit_fifo = new fifo_flit("fpm_flit_fifo", -1, ceil(184.0*64/256));
        fpm_flit_server = new server_flit("fpm_flit_server");

        this->targets[0].bind(fpm_flit_fifo->target);

        fpm_flit_fifo->full.bind(full[0]);
        fpm_flit_fifo->initiator.bind(fpm_flit_server->target);

        fpm_flit_server->initiator.bind(this->initiators[0]);
    }

    ~fpm_flit() {
        delete fpm_flit_fifo;
        delete fpm_flit_server;
    }
};

class fpm_rule: public stage {
    replicate        *fpm_len_replicate;
    fifo_flit        *fpm_widelen_fifo[8];
    server_flit      *fpm_widelen_rule_server[8];
    fifo_flit        *fpm_len_fifo[8];
    server_flit      *fpm_len_rule_server[8];
    fusion_server    *fpm_len_fuse;

    sc_signal<bool, SC_MANY_WRITERS> fpm_widelen_full[8], fpm_len_full[8];

public:
    fpm_rule(::sc_core::sc_module_name name) : stage(name, 1, 1) {
        fpm_len_replicate = new replicate("fpm_len_replicate", 8);
        for (int i = 0; i < 8; i++) {
            fpm_widelen_fifo[i] = new fifo_flit(("fpm_widelen_fifo_" + std::to_string(i)).c_str(), -1, 1);
            fpm_widelen_rule_server[i] = new server_flit(("fpm_widelen_rule_server_" + std::to_string(i)).c_str());
            fpm_len_fifo[i] = new fifo_flit(("fpm_len_fifo_" + std::to_string(i)).c_str(), -1, 1);
            fpm_len_rule_server[i] = new server_flit(("fpm_len_rule_server_" + std::to_string(i)).c_str());
        }
        fpm_len_fuse = new fusion_server("fpm_len_fuse", "-1", {1, 1, 1, 1, 1, 1, 1, 1});

        this->targets[0].bind(fpm_len_replicate->target);
        for (int i = 0; i < 8; i++) {
            fpm_len_replicate->initiators.bind(fpm_widelen_fifo[i]->target);
            fpm_len_replicate->blocked_sockets[i](fpm_widelen_full[i]);

            fpm_widelen_fifo[i]->full.bind(fpm_widelen_full[i]);
            fpm_widelen_fifo[i]->initiator.bind(fpm_widelen_rule_server[i]->target);
            fpm_widelen_rule_server[i]->initiator.bind(fpm_len_fifo[i]->target);

            fpm_len_fifo[i]->full.bind(fpm_len_full[i]);
            fpm_len_fifo[i]->initiator.bind(fpm_len_rule_server[i]->target);
            fpm_len_rule_server[i]->initiator.bind(fpm_len_fuse->targets);
        }
        fpm_len_fuse->initiator.bind(this->initiators[0]);
    }

    ~fpm_rule() {
        delete fpm_len_replicate;
        for (int i = 0; i < 8; i++) {
            delete fpm_widelen_fifo[i];
            delete fpm_widelen_rule_server[i];
            delete fpm_len_fifo[i];
            delete fpm_len_rule_server[i];
        }
        delete fpm_len_fuse;
    }
};

class pg: public stage {
    fork_dd          *fpm2pg_fork;
    sink             *fpm_sink;

    fifo_flit        *pg_rule_fifo;
    server_flit      *pg_rule_server;

    sc_signal<bool, SC_MANY_WRITERS> pg_rule_full, fpm_sink_full;

public:
    pg(::sc_core::sc_module_name name) : stage(name, 1, 1) {
        fpm2pg_fork = new fork_dd("fpm2pg_fork", 2);
        fpm_sink = new sink("fpm_sink", "-1");

        pg_rule_fifo = new fifo_flit("pg_rule_fifo", -1, 100);
        pg_rule_server = new server_flit("pg_rule_server");

        this->targets[0].bind(fpm2pg_fork->target);

        fpm2pg_fork->initiators.bind(fpm_sink->socket);
        fpm2pg_fork->initiators.bind(pg_rule_fifo->target);
        fpm2pg_fork->blocked_sockets[0](fpm_sink_full);
        fpm2pg_fork->blocked_sockets[1](pg_rule_full);
        fpm_sink_full = false;

        pg_rule_fifo->full.bind(pg_rule_full);
        pg_rule_fifo->initiator.bind(pg_rule_server->target);

        pg_rule_server->initiator.bind(this->initiators[0]);
    }

    ~pg() {
        delete fpm2pg_fork;
        delete fpm_sink;
        delete pg_rule_fifo;
        delete pg_rule_server;
    }
};

class nfpm_flit: public stage {
    fork_dd         *pg2nfpm_fork;
    sink            *pg_sink;

    fork_overflow   *nfpm_overflow_fork;
    passthrough     *overflow_passthrough;

    fifo_flit       *nfpm_flit_fifo;
    server_flit     *nfpm_flit_server;

    sc_signal<bool, SC_MANY_WRITERS> nfpm_flit_full, pg_fork_blocked[2];
public:
    nfpm_flit(::sc_core::sc_module_name name) : stage(name, 2, 1) {
        pg2nfpm_fork = new fork_dd("pg2nfpm_fork", 2);
        pg_sink = new sink("pg_sink", "-1");

        nfpm_overflow_fork = new fork_overflow("nfpm_overflow_fork", 2);
        overflow_passthrough = new passthrough("overflow_passthrough");

        nfpm_flit_fifo = new fifo_flit("nfpm_flit_fifo", 2048, ceil(184.0*64/128));
        nfpm_flit_server = new server_flit("nfpm_flit_server");

        this->targets[0].bind(pg2nfpm_fork->target);

        pg2nfpm_fork->initiators.bind(pg_sink->socket);
        pg2nfpm_fork->initiators.bind(nfpm_overflow_fork->target);
        pg2nfpm_fork->blocked_sockets[0](pg_fork_blocked[0]);
        pg2nfpm_fork->blocked_sockets[1](pg_fork_blocked[1]);
        pg_fork_blocked[0] = false;
        pg_fork_blocked[1] = false;

        nfpm_overflow_fork->initiators.bind(nfpm_flit_fifo->target);
        nfpm_overflow_fork->initiators.bind(overflow_passthrough->target);
        overflow_passthrough->initiator.bind(this->initiators[0]);

        full_in[0] = &nfpm_overflow_fork->blocked_sockets[1];
        nfpm_overflow_fork->blocked_sockets[0](nfpm_flit_full);

        nfpm_flit_fifo->full.bind(nfpm_flit_full);
        nfpm_flit_fifo->initiator.bind(nfpm_flit_server->target);

        nfpm_flit_server->initiator.bind(this->initiators[1]);
    }

    ~nfpm_flit() {
        delete pg2nfpm_fork;
        delete pg_sink;
        delete nfpm_overflow_fork;
        delete overflow_passthrough;
        delete nfpm_flit_fifo;
        delete nfpm_flit_server;
    }
};

class nfpm_rule: public stage {
    fifo_flit       *nfpm_rule_fifo;
    server_flit     *nfpm_rule_server;

public:
    nfpm_rule(::sc_core::sc_module_name name) : stage(name, 1, 1) {
        nfpm_rule_fifo = new fifo_flit("nfpm_rule_fifo", -1, 100);
        nfpm_rule_server = new server_flit("nfpm_rule_server");

        this->targets[0].bind(nfpm_rule_fifo->target);

        nfpm_rule_fifo->full.bind(full[0]);
        nfpm_rule_fifo->initiator.bind(nfpm_rule_server->target);

        nfpm_rule_server->initiator.bind(this->initiators[0]);
    }

    ~nfpm_rule() {
        delete nfpm_rule_fifo;
        delete nfpm_rule_server;
    }
};

class cpu: public stage {
    fork_dd         *nfpm2cpu_fork;
    sink            *nfpm_sink;

    passthrough     *overflow_passthrough;

    merge           *cpu_merge;
    fifo_flit       *cpu_fifo;
    sink            *cpu_sink;

    sc_signal<bool, SC_MANY_WRITERS> nfpm_sink_full;

public:
    cpu(::sc_core::sc_module_name name) : stage(name, 0, 2) {
        nfpm2cpu_fork = new fork_dd("nfpm2cpu_fork", 2);
        nfpm_sink = new sink("nfpm_sink", "-1");

        overflow_passthrough = new passthrough("overflow_passthrough");

        cpu_merge = new merge("cpu_merge");
        cpu_fifo = new fifo_flit("cpu_fifo", -1, ceil(184.0*64/256));
        cpu_sink = new sink("cpu_sink", "-1");

        this->targets[0].bind(nfpm2cpu_fork->target);

        nfpm2cpu_fork->initiators.bind(nfpm_sink->socket);
        nfpm2cpu_fork->initiators.bind(cpu_merge->targets);
        nfpm2cpu_fork->blocked_sockets[0](nfpm_sink_full);
        nfpm2cpu_fork->blocked_sockets[1](full[1]);
        nfpm_sink_full = false;

        this->targets[1].bind(overflow_passthrough->target);
        overflow_passthrough->initiator.bind(cpu_merge->targets);
        cpu_merge->initiator.bind(cpu_fifo->target);
        cpu_fifo->full.bind(full[1]);
        cpu_fifo->initiator.bind(cpu_sink->socket);
    }

    ~cpu() {
        delete nfpm2cpu_fork;
        delete nfpm_sink;
        delete overflow_passthrough;
        delete cpu_merge;
        delete cpu_fifo;
        delete cpu_sink;
    }
};

class pigasus_source: public source_trace {
public:
    pigasus_source(sc_core::sc_module_name name, std::string filename,
        bool is_open_system, unsigned int avg_window = 10)
        : source_trace(name, filename, is_open_system, avg_window) {}

    void process_packet(std::unordered_map<std::string, double> packet_data,
        std::unordered_map<std::string, double> &module_params) {
        module_params["top.initiator"] = (packet_data["packet_size"] * 64 / 256.0);

        module_params["top.fpm_flit.fpm_flit_fifo"] = ceil(packet_data["packet_size"] * 64 / 256);
        module_params["top.fpm_flit.fpm_flit_server"] = ceil(packet_data["packet_size"] * 64 / 256);

        for (int i = 0; i < 8; i++) {
            module_params["top.fpm_rule.fpm_widelen_fifo_" + std::to_string(i)] = floor(packet_data["sm_widerules_" + std::to_string(i)] / 32);
            module_params["top.fpm_rule.fpm_widelen_rule_server_" + std::to_string(i)] = floor(packet_data["sm_widerules_" + std::to_string(i)] / 32);
            module_params["top.fpm_rule.fpm_len_fifo_" + std::to_string(i)] = packet_data["sm_rules_" + std::to_string(i)];
            module_params["top.fpm_rule.fpm_len_rule_server_" + std::to_string(i)] = packet_data["sm_rules_" + std::to_string(i)];
        }

        module_params["top.pg.fpm2pg_fork"] = (packet_data["sm_rules"] == 0) ? 0 : 1;

        module_params["top.pg.pg_rule_fifo"] = ceil(packet_data["sm_rules"] / 4);
        module_params["top.pg.pg_rule_server"] = ceil(packet_data["sm_rules"] / 4);

        module_params["top.nfpm_flit.pg2nfpm_fork"] = (packet_data["pg_rules"] == 0) ? 0 : 1;

        module_params["top.nfpm_flit.nfpm_flit_fifo"] = ceil(packet_data["packet_size"] * 64 / 256);
        module_params["top.nfpm_flit.nfpm_flit_server"] = ceil(packet_data["packet_size"] * 64 / 128);
        module_params["top.nfpm_rule.nfpm_rule_fifo"] = ceil(packet_data["pg_rules"] / 2);
        module_params["top.nfpm_rule.nfpm_rule_server"] = ceil(packet_data["pg_rules"] / 2);

        module_params["top.cpu.nfpm2cpu_fork"] = (packet_data["nf_rules"] == 0) ? 0 : 1;

        module_params["top.cpu.cpu_fifo"] = packet_data["packet_size"] * 64 / 256;
    }
};

std::string trace_file_name;


SC_MODULE(Top)
{
    pigasus_source  *initiator;
    stage           *stages[6];

    SC_CTOR(Top) {

        // Instantiate components
        initiator   = new pigasus_source("initiator", trace_file_name, false);

        stages[0] = new fpm_flit("fpm_flit");
        stages[1] = new fpm_rule("fpm_rule");
        stages[2] = new pg("pg");
        stages[3] = new nfpm_flit("nfpm_flit");
        stages[4] = new nfpm_rule("nfpm_rule");
        stages[5] = new cpu("cpu");

        // Connect components
        initiator->socket.bind(stages[0]->targets[0]);
        stages[0]->initiators[0].bind(stages[1]->targets[0]);
        stages[1]->initiators[0].bind(stages[2]->targets[0]);
        stages[2]->initiators[0].bind(stages[3]->targets[0]);

        stages[3]->initiators[0].bind(stages[5]->targets[1]);
        stages[3]->initiators[1].bind(stages[4]->targets[0]);
        stages[3]->bind_full(stages[5]->get_full(1), 0);

        stages[4]->initiators[0].bind(stages[5]->targets[0]);
    }

    ~Top() {
        delete initiator;

        delete stages[0];
        delete stages[1];
        delete stages[2];
        delete stages[3];
        delete stages[4];
        delete stages[5];
    }
};

int sc_main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <trace_file>" << std::endl;
        return 1;
    }
    trace_file_name = argv[1];

    // Get file name without extension and path
    std::string trace_file_name_str = trace_file_name;
    size_t last_slash = trace_file_name_str.find_last_of("/");
    if (last_slash != std::string::npos) {
        trace_file_name_str = trace_file_name_str.substr(last_slash + 1);
    }
    size_t last_dot = trace_file_name_str.find_last_of(".");
    if (last_dot != std::string::npos) {
        trace_file_name_str = trace_file_name_str.substr(0, last_dot);
    }

    sc_report_handler::set_verbosity_level(SC_LOW);
    faas::set_output_dir(("./outputs/pigasus_flit_opt/" + trace_file_name_str).c_str());
    sc_set_time_resolution(10, SC_MS);
    faas::set_global_seed(time(NULL));

    Top top("top");
    // faas::initialize_graph("pigasus");

    faas::run_simulation();

    // faas::create_graph();

    // recorder::plot("fifo_occupancy.png", {"top.initiator_inst_throughput"});
    // recorder::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
