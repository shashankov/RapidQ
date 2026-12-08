#include "source_trace.h"
#include "fifo.h"
#include "fifo_flit.h"
#include "server_flit.h"
#include "replicate.h"
#include "fusion_server.h"
#include "fork_dd.h"
#include "fork_overflow.h"
#include "merge.h"
#include "sink.h"
#include "passthrough.h"

#include <iostream>
#include <fstream>
#include <list>

// Abstract class for a stage in the pipeline
class stage: public rapidq_module {
protected:
    int num_initiators, num_targets;

    sc_core::sc_signal<bool, SC_MANY_WRITERS> *full;
    sc_core::sc_in<bool> **full_in;
public:
    stage(::sc_core::sc_module_name name, int num_initiators, int num_targets) : rapidq_module(name),
        num_initiators(num_initiators), num_targets(num_targets),
        initiators("initiators", num_initiators), targets("targets", num_targets) {
        if (num_initiators > 0) {
            full_in = new sc_core::sc_in<bool>*[num_initiators];
            for (int i = 0; i < num_initiators; i++) {
                full_in[i] = nullptr;
            }
        }
        if (num_targets > 0) {
            full = new sc_core::sc_signal<bool, SC_MANY_WRITERS>[num_targets];
        }

        this->set_module_type(rapidq_module::type::RAPIDQ_STAGE);
        this->set_module_done(true);
    }

    sc_signal<bool, SC_MANY_WRITERS> &get_full(int target_id = 0) {
        return full[target_id];
    }

    void bind_full(sc_core::sc_signal<bool, SC_MANY_WRITERS> &full, int initiator_id = 0) {
        if (full_in[initiator_id] == nullptr) {
            SC_REPORT_WARNING("stage", "full_out not initialized");
        } else if (full_in[initiator_id]->bind_count() > 0) {
                SC_REPORT_WARNING("stage", "full_out already bound");
        } else {
            full_in[initiator_id]->bind(full);
        }
    }

    int get_num_initiators() {
        return num_initiators;
    }

    int get_num_targets() {
        return num_targets;
    }

    sc_vector<rapidq_initiator_socket<>> initiators;
    sc_vector<rapidq_target_socket<>> targets;
};

class fpm_flit: public stage {
    fifo_flit        *fpm_flit_fifo;
    server_flit      *fpm_flit_server;

public:
    fpm_flit(::sc_core::sc_module_name name, uint64_t *fifo_sizes = nullptr) : stage(name, 1, 1) {
        uint64_t fpm_flit_fifo_size = (fifo_sizes != nullptr) ? fifo_sizes[0] : -1;
        std::cout << "FPM FLIT FIFO SIZE: " << fpm_flit_fifo_size << std::endl;

        fpm_flit_fifo = new fifo_flit("fpm_flit_fifo", fpm_flit_fifo_size, 0 * ceil(184.0*64/256));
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
    fpm_rule(::sc_core::sc_module_name name, uint64_t *fifo_sizes = nullptr) : stage(name, 1, 1) {
        uint64_t widelen_fifo_size = (fifo_sizes != nullptr) ? fifo_sizes[0] : -1;
        uint64_t len_fifo_size = (fifo_sizes != nullptr) ? fifo_sizes[1] : -1;

        fpm_len_replicate = new replicate("fpm_len_replicate", 8);
        for (int i = 0; i < 8; i++) {
            fpm_widelen_fifo[i] = new fifo_flit(("fpm_widelen_fifo_" + std::to_string(i)).c_str(), widelen_fifo_size, 0 * 1);
            fpm_widelen_rule_server[i] = new server_flit(("fpm_widelen_rule_server_" + std::to_string(i)).c_str());
            fpm_len_fifo[i] = new fifo_flit(("fpm_len_fifo_" + std::to_string(i)).c_str(), len_fifo_size, 0 * 1);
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
    pg(::sc_core::sc_module_name name, uint64_t *fifo_sizes = nullptr) : stage(name, 1, 1) {
        uint64_t pg_rule_fifo_size = (fifo_sizes != nullptr) ? fifo_sizes[0] : -1;

        fpm2pg_fork = new fork_dd("fpm2pg_fork", 2);
        fpm_sink = new sink("fpm_sink", "-1");

        pg_rule_fifo = new fifo_flit("pg_rule_fifo", pg_rule_fifo_size, 0 * 1);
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

class nfpm: public stage {
    fork_dd         *pg2nfpm_fork;
    sink            *pg_sink;

    fork_overflow   *nfpm_overflow_fork;
    passthrough     *overflow_passthrough;

    replicate       *nfpm_replicate;

    fifo_flit       *nfpm_flit_fifo;
    server_flit     *nfpm_flit_server;

    fifo_flit       *nfpm_rule_fifo;
    fifo_flit       *nfpm_fingerprint_fifo;
    fusion_server   *nfpm_rule_fuse;

    server_flit     *nfpm_rule_server;

    sc_signal<bool, SC_MANY_WRITERS> nfpm_flit_full, pg_fork_blocked[2], dummy_full, nfpm_rule_full, nfpm_fingerprint_full;
    sc_in<bool>     dummy_full_in;
public:
    nfpm(::sc_core::sc_module_name name, uint64_t *fifo_sizes = nullptr) : stage(name, 2, 1) {
        uint64_t nfpm_flit_fifo_size = (fifo_sizes != nullptr) ? fifo_sizes[0] : -1;
        uint64_t nfpm_rule_fifo_size = (fifo_sizes != nullptr) ? fifo_sizes[1] : -1;
        uint64_t nfpm_fingerprint_fifo_size = (fifo_sizes != nullptr) ? fifo_sizes[2] : -1;

        pg2nfpm_fork = new fork_dd("pg2nfpm_fork", 2);
        pg_sink = new sink("pg_sink", "-1");

        nfpm_overflow_fork = new fork_overflow("nfpm_overflow_fork", 2);
        overflow_passthrough = new passthrough("overflow_passthrough");

        nfpm_replicate = new replicate("nfpm_replicate", 2);

        nfpm_flit_fifo = new fifo_flit("nfpm_flit_fifo", nfpm_flit_fifo_size, 0 * ceil(184.0*64/256));
        nfpm_flit_server = new server_flit("nfpm_flit_server");

        nfpm_rule_fifo = new fifo_flit("nfpm_rule_fifo", nfpm_rule_fifo_size, 0 * 1);
        nfpm_fingerprint_fifo = new fifo_flit("nfpm_fingerprint_fifo", nfpm_fingerprint_fifo_size, 0 * 1);
        nfpm_rule_fuse = new fusion_server("nfpm_rule_fuse", "-1", {1, 1});

        nfpm_rule_server = new server_flit("nfpm_rule_server");

        this->targets[0].bind(pg2nfpm_fork->target);

        pg2nfpm_fork->initiators.bind(pg_sink->socket);
        pg2nfpm_fork->initiators.bind(nfpm_overflow_fork->target);
        pg2nfpm_fork->blocked_sockets[0](pg_fork_blocked[0]);
        pg2nfpm_fork->blocked_sockets[1](pg_fork_blocked[1]);
        pg_fork_blocked[0] = false;
        pg_fork_blocked[1] = false;

        nfpm_overflow_fork->initiators.bind(nfpm_replicate->target);
        nfpm_overflow_fork->initiators.bind(overflow_passthrough->target);
        overflow_passthrough->initiator.bind(this->initiators[0]);

        full_in[0] = &dummy_full_in;
        nfpm_overflow_fork->blocked_sockets[0](nfpm_flit_full);
        nfpm_overflow_fork->blocked_sockets[1](dummy_full);
        dummy_full = true;

        nfpm_replicate->initiators.bind(nfpm_flit_fifo->target);
        nfpm_replicate->initiators.bind(nfpm_rule_fifo->target);
        nfpm_replicate->blocked_sockets[0](nfpm_flit_full);
        nfpm_replicate->blocked_sockets[1](nfpm_rule_full);

        nfpm_flit_fifo->full.bind(nfpm_flit_full);
        nfpm_flit_fifo->initiator.bind(nfpm_flit_server->target);

        nfpm_flit_server->initiator.bind(nfpm_fingerprint_fifo->target);

        nfpm_rule_fifo->full.bind(nfpm_rule_full);
        nfpm_rule_fifo->initiator.bind(nfpm_rule_fuse->targets);

        nfpm_fingerprint_fifo->full.bind(nfpm_fingerprint_full);
        nfpm_fingerprint_fifo->initiator.bind(nfpm_rule_fuse->targets);

        nfpm_rule_fuse->initiator.bind(nfpm_rule_server->target);

        nfpm_rule_server->initiator.bind(this->initiators[1]);
    }

    ~nfpm() {
        delete pg2nfpm_fork;
        delete pg_sink;
        delete nfpm_overflow_fork;
        delete overflow_passthrough;
        delete nfpm_replicate;
        delete nfpm_flit_fifo;
        delete nfpm_flit_server;
        delete nfpm_rule_fifo;
        delete nfpm_fingerprint_fifo;
        delete nfpm_rule_fuse;
        delete nfpm_rule_server;
    }
};

class cpu: public stage {
    fork_dd         *nfpm2cpu_fork;
    sink            *nfpm_sink;

    passthrough     *overflow_passthrough;

    merge           *cpu_merge;
    fifo       *cpu_fifo;
    sink            *cpu_sink;

    sc_signal<bool, SC_MANY_WRITERS> nfpm_sink_full;

public:
    cpu(::sc_core::sc_module_name name) : stage(name, 0, 2) {
        nfpm2cpu_fork = new fork_dd("nfpm2cpu_fork", 2);
        nfpm_sink = new sink("nfpm_sink", "-1");

        overflow_passthrough = new passthrough("overflow_passthrough");

        cpu_merge = new merge("cpu_merge");
        cpu_fifo = new fifo("cpu_fifo", -1, 0 * ceil(184.0*64/256));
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
    std::vector<double> mod_sizes;
public:
    pigasus_source(sc_core::sc_module_name name, std::string filename, std::string mod_sizes_filename,
        bool is_open_system, unsigned int avg_window = 10)
        : source_trace(name, filename, is_open_system, avg_window) {
        std::ifstream mod_sizes_file(mod_sizes_filename);
        if (!mod_sizes_file.is_open()) {
            std::cout << "Could not open file " << mod_sizes_filename << std::endl;
            exit(1);
        }
        double mod_size;
        while (mod_sizes_file >> mod_size) {
            mod_sizes.push_back(mod_size);
        }
        if (mod_sizes.size() < 12) {
            std::cerr << "Error: Expected at least 12 mod sizes in " << mod_sizes_filename << ", got " << mod_sizes.size() << std::endl;
            exit(1);
        }
    }

    void process_packet(std::unordered_map<std::string, double> packet_data,
        std::unordered_map<std::string, double> &module_params) {
        module_params["top.initiator"] = (packet_data["packet_size"] * 64 / 250.0);

        module_params["top.fpm_flit.fpm_flit_fifo"] = ceil(packet_data["packet_size"] * 64 / (256.0 * mod_sizes[0]));
        module_params["top.fpm_flit.fpm_flit_server"] = ceil(packet_data["packet_size"] * 64 / (256.0 * mod_sizes[0]));

        for (int i = 0; i < 8; i++) {
            // module_params["top.fpm_rule.fpm_widelen_fifo_" + std::to_string(i)] = ceil(packet_data["packet_size"] * 64 / (256.0 * mod_sizes[0]));
            module_params["top.fpm_rule.fpm_widelen_fifo_" + std::to_string(i)] = ceil(packet_data["sm_widerules_" + std::to_string(i)] / 32);
            module_params["top.fpm_rule.fpm_widelen_rule_server_" + std::to_string(i)] = ceil(packet_data["sm_widerules_" + std::to_string(i)] / 32);
            // module_params["top.fpm_rule.fpm_len_fifo_" + std::to_string(i)] = ceil(packet_data["packet_size"] * 64 / (256.0 * mod_sizes[0]));
            module_params["top.fpm_rule.fpm_len_fifo_" + std::to_string(i)] = ceil(packet_data["sm_rules_" + std::to_string(i)] / mod_sizes[1 + i]);
            module_params["top.fpm_rule.fpm_len_rule_server_" + std::to_string(i)] = ceil(packet_data["sm_rules_" + std::to_string(i)] / mod_sizes[1 + i]);
        }

        module_params["top.pg.fpm2pg_fork"] = (packet_data["sm_rules"] == 0) ? 0 : 1;

        // module_params["top.pg.pg_rule_fifo"] = ceil(packet_data["packet_size"] * 64 / (256.0 * mod_sizes[0]));
        module_params["top.pg.pg_rule_fifo"] = ceil(packet_data["sm_rules"] / (4.0 * mod_sizes[9]));
        module_params["top.pg.pg_rule_server"] = ceil(packet_data["sm_rules"] / (4.0 * mod_sizes[9]));

        module_params["top.nfpm.pg2nfpm_fork"] = (packet_data["pg_rules"] == 0) ? 0 : 1;

        module_params["top.nfpm.nfpm_flit_fifo"] = ceil(packet_data["packet_size"] * 64 / (256.0 * mod_sizes[0]));
        // module_params["top.nfpm.nfpm_flit_fifo"] = ceil(packet_data["packet_size"] * 64 / (256.0 * mod_sizes[0]));
        module_params["top.nfpm.nfpm_flit_server"] = ceil(packet_data["packet_size"] * 64 / (128.0 * mod_sizes[10]));
        // module_params["top.nfpm.nfpm_rule_fifo"] = ceil(packet_data["packet_size"] * 64 / (256.0 * mod_sizes[0]));
        module_params["top.nfpm.nfpm_rule_fifo"] = ceil(packet_data["pg_rules"] / (2.0 * mod_sizes[11]));
        module_params["top.nfpm.nfpm_rule_server"] = ceil(packet_data["pg_rules"] / (2.0 * mod_sizes[11]));
        // module_params["top.nfpm.nfpm_fingerprint_fifo"] = ceil(packet_data["packet_size"] * 64 / (256.0 * mod_sizes[0]));
        module_params["top.nfpm.nfpm_fingerprint_fifo"] = 1;

        module_params["top.cpu.nfpm2cpu_fork"] = (packet_data["nf_rules"] == 0) ? 0 : 1;

        module_params["top.cpu.cpu_fifo"] = ceil(packet_data["packet_size"] * 64 / (256.0 * mod_sizes[0]));
        // module_params["top.cpu.cpu_fifo"] = ceil(packet_data["packet_size"] * 64 / (256.0 * mod_sizes[0]));
    }
};


typedef std::list<std::pair<std::pair<int, int>, std::pair<int, int>>> con_graph_t;
class Top: public ::sc_core::sc_module {
    int num_stages = 5;
public:
    pigasus_source  *initiator;
    stage           *stages[5];
    std::deque<sink> sinks;
    sc_signal<bool, SC_MANY_WRITERS> full;

    Top(::sc_core::sc_module_name name, int num_stages, std::string trace_filename, std::string mod_sizes_filename,
        con_graph_t socket_graph, con_graph_t full_graph, std::string fifo_sizes_filename = "") : ::sc_core::sc_module(name),
        num_stages(num_stages) {

        // Read FIFO sizes from file
        std::vector<uint64_t> fifo_sizes;
        std::ifstream fifo_sizes_file(fifo_sizes_filename);
        if (!fifo_sizes_file.is_open()) {
            std::cout << "Could not open FIFO sizes file " << fifo_sizes_filename << std::endl;
            std::cout << "Using default FIFO sizes" << std::endl;

            fifo_sizes = std::vector<uint64_t>(8, -1);
        } else {
            uint64_t fifo_size;
            while (fifo_sizes_file >> fifo_size) {
                fifo_sizes.push_back(fifo_size);
            }
            if (fifo_sizes.size() < 7) {
                std::cerr << "Error: Expected at least 7 fifo sizes in " << fifo_sizes_filename << ", got " << fifo_sizes.size() << std::endl;
                exit(1);
            }
        }

        // Instantiate components
        initiator   = new pigasus_source("initiator", trace_filename, mod_sizes_filename, true);

        switch (num_stages) {
            case 5:
                stages[4] = new cpu("cpu");
            case 4:
                stages[3] = new nfpm("nfpm", &fifo_sizes[4]);
            case 3:
                stages[2] = new pg("pg", &fifo_sizes[3]);
            case 2:
                stages[1] = new fpm_rule("fpm_rule", &fifo_sizes[1]);
            case 1:
                stages[0] = new fpm_flit("fpm_flit", &fifo_sizes[0]);
                break;
            default:
                std::cout << "Invalid number of stages" << std::endl;
                exit(1);
        }

        std::vector<std::vector<bool>> sinks_needed;
        for (int i = 0; i < num_stages; i++) {
            sinks_needed.emplace_back(stages[i]->get_num_initiators(), true);
        }

        initiator->socket.bind(stages[0]->targets[0]);
        for (auto &edge: socket_graph) {
            if (edge.first.first < num_stages && edge.second.first < num_stages) {
                stages[edge.first.first]->initiators[edge.first.second].bind(stages[edge.second.first]->targets[edge.second.second]);
                sinks_needed[edge.first.first][edge.first.second] = false;
            }
        }

        for (auto &edge: full_graph) {
            if (edge.first.first < num_stages && edge.second.first < num_stages) {
                stages[edge.first.first]->bind_full(stages[edge.second.first]->get_full(edge.second.second), edge.first.second);
            }
        }

        full = false;
        for (int i = 0; i < num_stages; i++) {
            for (unsigned j = 0; j < sinks_needed[i].size(); j++) {
                if (sinks_needed[i][j]) {
                    std::cout << "Creating sink " << i << " " << j << std::endl;
                    sinks.emplace_back(("sink_" + std::to_string(i) + "_" + std::to_string(j)).c_str(), "-1");
                    stages[i]->initiators[j].bind(sinks.back().socket);
                    stages[i]->bind_full(full, j);
                }
            }
        }

        // Connect components
        // stages[0]->initiators[0].bind(stages[1]->targets[0]);
        // stages[1]->initiators[0].bind(stages[2]->targets[0]);
        // stages[2]->initiators[0].bind(stages[3]->targets[0]);

        // stages[3]->initiators[0].bind(stages[5]->targets[1]);
        // stages[3]->initiators[1].bind(stages[4]->targets[0]);
        // stages[3]->bind_full(stages[5]->get_full(1), 0);

        // stages[4]->initiators[0].bind(stages[5]->targets[0]);
    }

    ~Top() {
        delete initiator;

        for (int i = 0; i < num_stages; i++) {
            delete stages[i];
        }
    }
};

int sc_main(int argc, char* argv[]) {
    if (argc < 4) {
        std::cerr << "Usage: " << argv[0] << " <trace_file> <num_stages> <mod_sizes_file> [fifo_sizes_file]" << std::endl;
        return 1;
    }
    std::string trace_filename = argv[1];

    // Get file name without extension and path
    std::string trace_file_name_str = trace_filename;
    size_t last_slash = trace_file_name_str.find_last_of("/");
    if (last_slash != std::string::npos) {
        trace_file_name_str = trace_file_name_str.substr(last_slash + 1);
    }
    size_t last_dot = trace_file_name_str.find_last_of(".");
    if (last_dot != std::string::npos) {
        trace_file_name_str = trace_file_name_str.substr(0, last_dot);
    }

    sc_report_handler::set_verbosity_level(SC_LOW);
    rapidq::set_output_dir(("outputs/pigasus_fccm_flit/" + trace_file_name_str + "/").c_str());
    sc_set_time_resolution(10, SC_MS);
    rapidq::set_global_seed(time(NULL));

    Top top("top", atoi(argv[2]), trace_filename, argv[3], {
        {{0, 0}, {1, 0}},
        {{1, 0}, {2, 0}},
        {{2, 0}, {3, 0}},
        {{3, 0}, {4, 1}},
        {{3, 1}, {4, 0}}},
        {{{3, 0}, {4, 1}}}, (argc > 4 ? argv[4] : ""));
    // rapidq::initialize_graph("pigasus");

    rapidq::run_simulation();
    std::cout << "Simulation ended at " << sc_core::sc_time_stamp() << std::endl;
    // rapidq::run_simulation(sc_time::from_seconds(100E-6*400E6), -1, 0, true);

    // rapidq::create_graph();

    // recorder::plot("fifo_occupancy.png", {"top.initiator_inst_throughput"});
    // recorder::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
