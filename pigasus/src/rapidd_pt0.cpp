#include "source_trace.h"
#include "fifo.h"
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
    fifo        *fpm_flit_fifo;
    server_flit      *fpm_flit_server;

public:
    fpm_flit(::sc_core::sc_module_name name, double latency_cutoff) : stage(name, 1, 1) {
        fpm_flit_fifo = new fifo("fpm_flit_fifo", -1, ceil(184.0*64/256));
        fpm_flit_server = new server_flit("fpm_flit_server");

        this->targets[0].bind(fpm_flit_fifo->target);

        fpm_flit_fifo->full.bind(full[0]);
        fpm_flit_fifo->initiator.bind(fpm_flit_server->target);

        fpm_flit_server->initiator.bind(this->initiators[0]);

        fpm_flit_fifo->add_stat<sc_time>("latency", recorder::stat_type::SUM, recorder::modifier_type::GT, {sc_time::from_seconds(latency_cutoff * 400E6)});
    }

    ~fpm_flit() {
        delete fpm_flit_fifo;
        delete fpm_flit_server;
    }
};

class fpm_rule: public stage {
    replicate        *fpm_len_replicate;
    fifo        *fpm_widelen_fifo[8];
    server_flit      *fpm_widelen_rule_server[8];
    fifo        *fpm_len_fifo[8];
    server_flit      *fpm_len_rule_server[8];
    fusion_server    *fpm_len_fuse;

    sc_signal<bool, SC_MANY_WRITERS> fpm_widelen_full[8], fpm_len_full[8];

public:
    fpm_rule(::sc_core::sc_module_name name, double latency_cutoff) : stage(name, 1, 1) {
        fpm_len_replicate = new replicate("fpm_len_replicate", 8);
        for (int i = 0; i < 8; i++) {
            fpm_widelen_fifo[i] = new fifo(("fpm_widelen_fifo_" + std::to_string(i)).c_str(), -1, 1);
            fpm_widelen_rule_server[i] = new server_flit(("fpm_widelen_rule_server_" + std::to_string(i)).c_str());
            fpm_len_fifo[i] = new fifo(("fpm_len_fifo_" + std::to_string(i)).c_str(), -1, 1);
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

            fpm_widelen_fifo[i]->add_stat<sc_time>("latency", recorder::stat_type::SUM, recorder::modifier_type::GT, {sc_time::from_seconds(latency_cutoff * 400E6)});
            fpm_len_fifo[i]->add_stat<sc_time>("latency", recorder::stat_type::SUM, recorder::modifier_type::GT, {sc_time::from_seconds(latency_cutoff * 400E6)});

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

class fpm_downshift: public stage {
    fifo       *fpm_downshift_fifo;
    server_flit      *fpm_downshift_server;
public:
    fpm_downshift(::sc_core::sc_module_name name, double latency_cutoff) : stage(name, 1, 1) {
        fpm_downshift_fifo = new fifo("fpm_downshift_fifo", -1, 200);
        fpm_downshift_server = new server_flit("fpm_downshift_server");

        this->targets[0].bind(fpm_downshift_fifo->target);

        fpm_downshift_fifo->full.bind(full[0]);
        fpm_downshift_fifo->initiator.bind(fpm_downshift_server->target);

        fpm_downshift_server->initiator.bind(this->initiators[0]);

        fpm_downshift_fifo->add_stat<sc_time>("latency", recorder::stat_type::SUM, recorder::modifier_type::GT, {sc_time::from_seconds(latency_cutoff * 400E6)});
    }

    ~fpm_downshift() {
        delete fpm_downshift_fifo;
        delete fpm_downshift_server;
    }
};

class fpm_helper: public stage {
    replicate       *fpm_helper_replicate;
    fifo            *fpm_helper_fifo;
    server_flit      *fpm_helper_server;
    passthrough     *fpm_bypass_pass;

    sc_signal<bool, SC_MANY_WRITERS> replicate_full[2];
public:
    fpm_helper(::sc_core::sc_module_name name, double latency_cutoff) : stage(name, 2, 1) {
        fpm_helper_replicate = new replicate("fpm_helper_replicate", 2);
        fpm_helper_fifo = new fifo("fpm_helper_fifo", -1, 200);
        fpm_helper_server = new server_flit("fpm_helper_server");
        fpm_bypass_pass = new passthrough("fpm_bypass_pass");

        this->targets[0].bind(fpm_helper_replicate->target);

        fpm_helper_replicate->initiators.bind(fpm_helper_fifo->target);
        fpm_helper_replicate->initiators.bind(fpm_bypass_pass->target);
        fpm_helper_replicate->blocked_sockets[0](replicate_full[0]);
        fpm_helper_replicate->blocked_sockets[1](replicate_full[1]);

        fpm_helper_fifo->full.bind(full[0]);
        fpm_helper_fifo->initiator.bind(fpm_helper_server->target);

        fpm_helper_server->initiator.bind(this->initiators[0]);
        fpm_bypass_pass->initiator.bind(this->initiators[1]);

        fpm_helper_fifo->add_stat<sc_time>("latency", recorder::stat_type::SUM, recorder::modifier_type::GT, {sc_time::from_seconds(latency_cutoff * 400E6)});
    }

    ~fpm_helper() {
        delete fpm_helper_replicate;
        delete fpm_helper_fifo;
        delete fpm_helper_server;
        delete fpm_bypass_pass;
    }
};

class fpm_join: public stage {
    fifo            *fpm_bypass_fifo;
    fifo            *fpm_helper_out_fifo;
    fusion_server   *fpm_join_fuse;
    server_flit     *fpm_join_server;
public:
    fpm_join(::sc_core::sc_module_name name, double latency_cutoff) : stage(name, 1, 2) {
        fpm_bypass_fifo = new fifo("fpm_bypass_fifo", -1, 200);
        fpm_helper_out_fifo = new fifo("fpm_helper_out_fifo", -1, 200);
        fpm_join_fuse = new fusion_server("fpm_join_fuse", "-1", {1, 1});
        fpm_join_server = new server_flit("fpm_join_server");

        this->targets[1].bind(fpm_bypass_fifo->target);
        this->targets[0].bind(fpm_helper_out_fifo->target);

        fpm_bypass_fifo->full.bind(full[0]);
        fpm_bypass_fifo->initiator.bind(fpm_join_fuse->targets);
        fpm_helper_out_fifo->full.bind(full[1]);
        fpm_helper_out_fifo->initiator.bind(fpm_join_fuse->targets);

        fpm_join_fuse->initiator.bind(fpm_join_server->target);
        fpm_join_server->initiator.bind(this->initiators[0]);

        fpm_bypass_fifo->add_stat<sc_time>("latency", recorder::stat_type::SUM, recorder::modifier_type::GT, {sc_time::from_seconds(latency_cutoff * 400E6)});
        fpm_helper_out_fifo->add_stat<sc_time>("latency", recorder::stat_type::SUM, recorder::modifier_type::GT, {sc_time::from_seconds(latency_cutoff * 400E6)});
    }

    ~fpm_join() {
        delete fpm_bypass_fifo;
        delete fpm_helper_out_fifo;
        delete fpm_join_fuse;
        delete fpm_join_server;
    }
};

class nfpm: public stage {
    fork_dd         *sm2nf_fork;
    sink            *sm_safe_sink;

    replicate       *nfpm_replicate;
    fifo            *nfpm_flit_fifo;
    fifo            *nfpm_rules_fifo;
    server_flit     *nfpm_flit_server;
    fifo            *nfpm_fingerprint_fifo;

    fusion_server   *nfpm_fuse;
    server_flit     *nfpm_rules_server;

    sc_signal<bool, SC_MANY_WRITERS> fifo_full[3], fork_full[2];

public:
    nfpm(::sc_core::sc_module_name name, double latency_cutoff) : stage(name, 1, 1) {
        sm2nf_fork = new fork_dd("sm2nf_fork", 2);
        sm_safe_sink = new sink("sm_safe_sink");

        nfpm_replicate = new replicate("nfpm_replicate", 2);
        nfpm_flit_fifo = new fifo("nfpm_flit_fifo", -1, ceil(184.0*64/256));
        nfpm_rules_fifo = new fifo("nfpm_rules_fifo", -1, 200);
        nfpm_flit_server = new server_flit("nfpm_flit_server");
        nfpm_fingerprint_fifo = new fifo("nfpm_fingerprint_fifo", -1, 1);

        nfpm_fuse = new fusion_server("nfpm_fuse", "-1", {1, 1});
        nfpm_rules_server = new server_flit("nfpm_rules_server");

        this->targets[0].bind(sm2nf_fork->target);
        sm2nf_fork->initiators.bind(sm_safe_sink->socket);
        sm2nf_fork->initiators.bind(nfpm_replicate->target);
        sm2nf_fork->blocked_sockets[0](fork_full[0]);
        sm2nf_fork->blocked_sockets[1](fork_full[1]);
        fork_full[0] = false;
        fork_full[1] = false;

        nfpm_replicate->initiators.bind(nfpm_flit_fifo->target);
        nfpm_replicate->initiators.bind(nfpm_rules_fifo->target);
        nfpm_replicate->blocked_sockets[0](fifo_full[0]);
        nfpm_replicate->blocked_sockets[1](fifo_full[1]);

        nfpm_flit_fifo->full.bind(fifo_full[0]);
        nfpm_flit_fifo->initiator.bind(nfpm_flit_server->target);

        nfpm_rules_fifo->full.bind(fifo_full[1]);
        nfpm_rules_fifo->initiator.bind(nfpm_fuse->targets);

        nfpm_flit_server->initiator.bind(this->nfpm_fingerprint_fifo->target);
        nfpm_fingerprint_fifo->full.bind(fifo_full[2]);
        nfpm_fingerprint_fifo->initiator.bind(nfpm_fuse->targets);

        nfpm_fuse->initiator.bind(nfpm_rules_server->target);
        nfpm_rules_server->initiator.bind(this->initiators[0]);

        nfpm_flit_fifo->add_stat<sc_time>("latency", recorder::stat_type::SUM, recorder::modifier_type::GT, {sc_time::from_seconds(latency_cutoff * 400E6)});
        nfpm_rules_fifo->add_stat<sc_time>("latency", recorder::stat_type::SUM, recorder::modifier_type::GT, {sc_time::from_seconds(latency_cutoff * 400E6)});
        nfpm_fingerprint_fifo->add_stat<sc_time>("latency", recorder::stat_type::SUM, recorder::modifier_type::GT, {sc_time::from_seconds(latency_cutoff * 400E6)});
    }

    ~nfpm() {
        delete sm2nf_fork;
        delete sm_safe_sink;
        delete nfpm_replicate;
        delete nfpm_flit_fifo;
        delete nfpm_rules_fifo;
        delete nfpm_flit_server;
        delete nfpm_fingerprint_fifo;
        delete nfpm_fuse;
        delete nfpm_rules_server;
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
        if (mod_sizes.size() < 14) {
            std::cerr << "Error: Expected at least 14 mod sizes in " << mod_sizes_filename << ", got " << mod_sizes.size() << std::endl;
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
            module_params["top.fpm_rule.fpm_widelen_fifo_" + std::to_string(i)] = ceil(packet_data["sm_widerules_count_" + std::to_string(i)] / 32);
            module_params["top.fpm_rule.fpm_widelen_rule_server_" + std::to_string(i)] = ceil(std::max((packet_data["sm_widerules_count_" + std::to_string(i)] / 32),
                                                                                             (packet_data["sm_rules_count_" + std::to_string(i)] / mod_sizes[i + 1])));
        }

        module_params["top.fpm_downshift.fpm_downshift_fifo"] = ceil(packet_data["sm_compacted_rules_count"] / 2);
        double rules_per_flit = packet_data["sm_compacted_rules_nonzero"] / (packet_data["sm_compacted_rules_count"] / 2);
        // When the module size is greater than 4 (as in the trace) the number of rules just scales
        // When the size is less than 4 but greater than the average number of rules per flit, compaction effects can be seen
        // When the size is less than the average number of rules per flit, full compaction has occurred and module size affects latency further
        double downshift_latency = packet_data["sm_compacted_rules_nonzero"] / (rules_per_flit *
                                   (mod_sizes[9] >= 1 ? mod_sizes[9] : std::min(1.0, mod_sizes[9] * 2 / rules_per_flit)));
        if (packet_data["sm_compacted_rules_nonzero"] == 0) {
            downshift_latency = 0;
        }
        module_params["top.fpm_downshift.fpm_downshift_server"] = ceil(downshift_latency);

        module_params["top.fpm_helper.fpm_helper_fifo"] = ceil(packet_data["sm_helper_in_rules_count"] / 2);
        module_params["top.fpm_helper.fpm_helper_server"] = ceil(packet_data["sm_helper_out_rules_nonzero"] / mod_sizes[10] / 2);

        module_params["top.fpm_join.fpm_bypass_fifo"] = ceil(packet_data["sm_no_ov_rules_count"] / 2);
        module_params["top.fpm_join.fpm_helper_out_fifo"] = ceil(packet_data["sm_helper_out_rules_count"] / 2);

        module_params["top.fpm_join.fpm_join_server"] = ceil(packet_data["sm_out_rules_nonzero"] / mod_sizes[11] / 2);

        // NFPM
        module_params["top.nfpm.sm2nf_fork"] = (packet_data["sm_out_rules_nonzero"] == 0) ? 0 : 1;
        module_params["top.nfpm.nfpm_flit_fifo"] = ceil(packet_data["packet_size"] * 64 / (256.0 * mod_sizes[0]));
        module_params["top.nfpm.nfpm_flit_server"] = ceil(packet_data["packet_size"] * 64 / (128.0 * mod_sizes[12]));
        module_params["top.nfpm.nfpm_rules_fifo"] = ceil(packet_data["sm_out_rules_nonzero"] / 2);
        module_params["top.nfpm.nfpm_rules_server"] = ceil(packet_data["pg_out_rules_nonzero"] / mod_sizes[13] / 2);
        module_params["top.nfpm.nfpm_fingerprint_fifo"] = 1;
    }
};

typedef std::list<std::pair<std::pair<int, int>, std::pair<int, int>>> con_graph_t;
class Top: public ::sc_core::sc_module {
    int num_stages = 5;
public:
    pigasus_source  *initiator;
    stage           *stages[6];
    std::deque<sink> sinks;
    sc_signal<bool, SC_MANY_WRITERS> full;

    Top(::sc_core::sc_module_name name, int num_stages, std::string trace_filename, std::string mod_sizes_filename,
        con_graph_t socket_graph, con_graph_t full_graph, double latency_cutoff = 10E-6) : ::sc_core::sc_module(name),
        num_stages(num_stages) {

        // Instantiate components
        initiator   = new pigasus_source("initiator", trace_filename, mod_sizes_filename, false);

        switch (num_stages) {
            case 6:
                stages[5] = new nfpm("nfpm", latency_cutoff);
            case 5:
                stages[4] = new fpm_join("fpm_join", latency_cutoff);
            case 4:
                stages[3] = new fpm_helper("fpm_helper", latency_cutoff);
            case 3:
                stages[2] = new fpm_downshift("fpm_downshift", latency_cutoff);
            case 2:
                stages[1] = new fpm_rule("fpm_rule", latency_cutoff);
            case 1:
                stages[0] = new fpm_flit("fpm_flit", latency_cutoff);
                break;
            default:
                std::cout << "Invalid number of stages" << std::endl;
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
    if (argc < 5) {
        std::cerr << "Usage: " << argv[0] << " <trace_file> <num_stages> <mod_sizes_file> <latency_cutoff>" << std::endl;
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
    rapidq::set_output_dir(("./outputs/rapidd_opt/" + trace_file_name_str + "_" + std::to_string((int) (atof(argv[4])*1E6))).c_str());
    sc_set_time_resolution(10, SC_MS);
    rapidq::set_global_seed(time(NULL));

    Top top("top", atoi(argv[2]), trace_filename, argv[3], {
        {{0, 0}, {1, 0}},
        {{1, 0}, {2, 0}},
        {{2, 0}, {3, 0}},
        {{3, 0}, {4, 0}},
        {{3, 1}, {4, 1}},
        {{4, 0}, {5, 0}}},
        {}, atof(argv[4]));
    // rapidq::initialize_graph("pigasus");

    rapidq::run_simulation();
    // rapidq::run_simulation(sc_time::from_seconds(100E-6*400E6), -1, 0, true);

    // rapidq::create_graph();

    // recorder::plot("fifo_occupancy.png", {"top.initiator_inst_throughput"});
    // recorder::plot("fifo_latency.png", {"top.initiator_inst_throughput", "top.initiator_latency"});
    // recorder::plot("fifo_out.png", {"top.fifo_occupancy", "top.initiator_latency"});

    return 0;
}
