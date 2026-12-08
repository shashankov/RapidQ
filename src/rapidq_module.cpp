#include "rapidq_module.h"

tlm::tlm_generic_payload* rapidq_mm_interface::malloc() {
    if (trans_pool.empty()) {
        tlm::tlm_generic_payload* new_trans = new tlm::tlm_generic_payload;
        new_trans->set_mm(this);

        rapidq_extension* new_ext = new rapidq_extension;
        new_trans->set_extension(new_ext);

        trans_pool.push(new_trans);
    }

    tlm::tlm_generic_payload* trans = trans_pool.front();
    trans->acquire();

    trans_pool.pop();

    return trans;
}

void rapidq_mm_interface::free(tlm::tlm_generic_payload* trans) {
    if (trans->get_data_ptr()) {
        delete[] trans->get_data_ptr();
        trans->set_data_ptr(nullptr);
    }

    rapidq_extension *ext;
    trans->get_extension(ext);
    if (ext) {
        ext->source_id.clear();
        ext->latency_recorder.clear();
        ext->birth_time = sc_core::SC_ZERO_TIME;
        ext->transaction_id = 0;
    }

    trace_extension *trace_ext;
    trans->get_extension(trace_ext);
    if (trace_ext) {
        trace_ext->params.clear();
    }

    routing_extension *route_ext;
    trans->get_extension(route_ext);
    if (route_ext) {
        route_ext->routes.clear();
    }

    trans->reset();
    trans_pool.push(trans);
}

rapidq_mm_interface::rapidq_mm_interface() {}

rapidq_mm_interface::~rapidq_mm_interface() {
    std::cout << "Destructing memory manager with max pool size: " << std::dec << trans_pool.size() << std::endl;
    while(!trans_pool.empty()) {
        tlm::tlm_generic_payload* trans = trans_pool.front();
        trans->free_all_extensions();
        delete trans;

        trans_pool.pop();
    }
}

tlm::tlm_extension_base* routing_extension::clone() const {
    routing_extension* ext = new routing_extension();
    ext->routes = this->routes;
    return ext;
}

void routing_extension::copy_from(tlm::tlm_extension_base const &ext) {
    routing_extension const &other = static_cast<routing_extension const &>(ext);

    this->routes = other.routes;
}

tlm::tlm_extension_base* trace_extension::clone() const {
    trace_extension* ext = new trace_extension();
    ext->params = this->params;
    return ext;
}

void trace_extension::copy_from(tlm::tlm_extension_base const &ext) {
    trace_extension const &other = static_cast<trace_extension const &>(ext);

    this->params = other.params;
}

tlm::tlm_extension_base* rapidq_extension::clone() const {
    rapidq_extension* ext = new rapidq_extension(this->transaction_id);
    ext->source_id = this->source_id;
    ext->birth_time = this->birth_time;
    ext->latency_recorder = this->latency_recorder;
    return ext;
}

void rapidq_extension::copy_from(tlm::tlm_extension_base const &ext) {
    rapidq_extension const &other = static_cast<rapidq_extension const &>(ext);

    this->source_id = other.source_id;
    this->birth_time = other.birth_time;
    this->latency_recorder = other.latency_recorder;
    this->transaction_id = other.transaction_id;
}

rapidq_mm_interface rapidq_module::mm;
std::unordered_map<std::string, unsigned> rapidq_module::module_name_map;
std::vector<std::pair<rapidq_module::type, rapidq_module*>> rapidq_module::module_map;
std::vector<bool> rapidq_module::module_done_vec;
unsigned rapidq_module::module_count = 0;

rapidq_module::rapidq_module(sc_core::sc_module_name name, std::string file_prefix)
    : sc_core::sc_module(name) {

    if (file_prefix != "") {
        this->file_prefix = file_prefix;
    } else {
        this->file_prefix = this->name();
    }

    module_id = module_count++;
    module_done_vec.push_back(false);
    module_map.emplace_back(type::RAPIDQ_STAGE, this);

    module_name_map[this->name()] = module_id;

    this->generator.seed(rapidq::get_global_seed() + module_id);
}

void rapidq_module::set_module_done(bool done) {
    module_done_vec[module_id] = done;

    if (done) {
        for (auto const &module_done: module_done_vec) {
            if (!module_done) {
                return;
            }
        }

        MODEL_REPORT(sc_core::SC_LOW) << "All modules are done" << std::endl;
        sc_core::sc_stop();
    }
}

void rapidq_module::before_end_of_elaboration() {
    if (rapidq::is_graph_on()) {
        std::string name = this->name();
        n = agnode(rapidq::g, (char *)name.substr(name.rfind('.') + 1).c_str(), 1);
        agsafeset(n, (char*) "colorscheme", (char*) "dark28", (char*) "");
        agsafeset(n, (char*) "shape", (char*) "box", (char*) "");
        switch(module_map[module_name_map[name]].first) {
            case rapidq_module::type::RAPIDQ_SOURCE:
            case rapidq_module::type::RAPIDQ_CLOSED_SOURCE:
                agsafeset(n, (char*) "color", (char*) "1", (char*) "");
                break;
            case rapidq_module::type::RAPIDQ_SINK:
                agsafeset(n, (char*) "color", (char*) "2", (char*) "");
                break;
            case rapidq_module::type::RAPIDQ_SERVER:
            case rapidq_module::type::RAPIDQ_PIPELINED_SERVER:
            case rapidq_module::type::RAPIDQ_PARALLEL_SERVER:
            case rapidq_module::type::RAPIDQ_FUSION_SERVER:
                agsafeset(n, (char*) "color", (char*) "3", (char*) "");
                break;
            case rapidq_module::type::RAPIDQ_FIFO:
                agsafeset(n, (char*) "color", (char*) "4", (char*) "");
                break;
            case rapidq_module::type::RAPIDQ_MONITOR:
                agsafeset(n, (char*) "color", (char*) "5", (char*) "");
                break;
            case rapidq_module::type::RAPIDQ_MERGE:
                agsafeset(n, (char*) "color", (char*) "6", (char*) "");
                break;
            case rapidq_module::type::RAPIDQ_FORK_OVERFLOW:
            case rapidq_module::type::RAPIDQ_FORK_RR:
            case rapidq_module::type::RAPIDQ_FORK_DD:
            case rapidq_module::type::RAPIDQ_FORK_BURST:
            case rapidq_module::type::RAPIDQ_REPLICATE:
                agsafeset(n, (char*) "color", (char*) "7", (char*) "");
                break;
            case rapidq_module::type::RAPIDQ_ROUTE_MODIFIER:
            case rapidq_module::type::RAPIDQ_ROUTE_MODIFIER_RR:
            case rapidq_module::type::RAPIDQ_STOCHASTIC_ROUTE_MODIFIER:
            case rapidq_module::type::RAPIDQ_CROSSBAR:
            case rapidq_module::type::RAPIDQ_ROUTER:
            case rapidq_module::type::RAPIDQ_ROUTING_TABLE:
            case rapidq_module::type::RAPIDQ_DOUBLE_RING:
            case rapidq_module::type::RAPIDQ_MESH_2D:
            case rapidq_module::type::RAPIDQ_STAGE:
                agsafeset(n, (char*) "color", (char*) "8", (char*) "");
                break;
        }
    }
}

int rapidq_module::set_property(std::string name, std::string value) {
    SC_REPORT_WARNING("Not Implemented", "set_property() not implemented");

    return -1;
}

void rapidq_module::replace_distribution(const std::string& type_str, const std::string& param) {
    if (this->distribution != nullptr) {
        delete this->distribution;
        this->distribution = nullptr;
    }
    this->distribution = rapidq_distribution_base::create_distribution(type_str, param);
}

void rapidq_module::replace_distribution(const std::string& type_str) {
    if (this->distribution != nullptr) {
        delete this->distribution;
        this->distribution = nullptr;
    }
    this->distribution = rapidq_distribution_base::create_distribution(type_str);
}

unsigned rapidq_module::get_id() {
    return module_id;
}

bool rapidq_module::are_all_modules_done() {
    for (auto const &module_done: module_done_vec) {
        if (!module_done) {
            return false;
        }
    }

    return true;
}
