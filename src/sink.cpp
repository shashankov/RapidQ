#include "sink.h"
#include <list>

void sink::create_distribution() {
    // Initialize distribution
    double p = throughput;

    MODEL_REPORT(SC_DEBUG) << "Setting up distribution p = " << p << std::endl;

    if (distribution != nullptr) {
        delete distribution;
    }

    if (p >= 0)    
        distribution = new std::exponential_distribution<double>(p);
}

void sink::start_of_simulation() {
    // Initialize distribution
    create_distribution();
}

void sink::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "trans delay = " << delay << std::endl;

    // PROBABLE BUG: What happens when multiple packets arrive out of order?
    // Can't use PEQ since using a blocking interface
    if (next_free_time > sc_time_stamp() + delay) {
        delay = next_free_time - sc_time_stamp();
        next_free_time += (throughput > 0 ? sc_core::sc_time::from_seconds((*distribution)(generator)) : SC_ZERO_TIME);
    } else {
        next_free_time = sc_time_stamp() + delay + (throughput >= 0 ? sc_core::sc_time::from_seconds((*distribution)(generator)) : SC_ZERO_TIME);
    }

    faas_extension* ext;
    trans.get_extension(ext);
    if (ext) {
        char msg[256];
        sprintf(msg, "%e %s %d", (next_free_time -
            ext->birth_time).to_seconds(), this->name(),
            ext->transaction_id);
        // ext->latency_recorder->record_event(ext->birth_time, msg);
        ext->latency_recorder->record_event(next_free_time, msg);
        latency_sum[ext->source_id].second += (next_free_time - ext->birth_time);
        latency_sum[ext->source_id].first++;
    }

    total_packets_received++;
    trans.set_response_status(tlm::TLM_OK_RESPONSE);
}

void sink::end_of_simulation() {
    std::list<std::pair<std::string, std::string>> avg_stats = {
        {"throughput", std::to_string(total_packets_received/next_free_time.to_seconds())}
    };

    sc_core::sc_time total_latency_sum = SC_ZERO_TIME;
    for (auto& latency : latency_sum) {
        total_latency_sum += latency.second.second;
        if (latency.second.first)
            avg_stats.push_back({std::string("latency from ") + faas_module::module_map[latency.first].second->name(), std::to_string(latency.second.second.to_seconds()/latency.second.first)});
        else
            avg_stats.push_back({std::string("latency from ") + faas_module::module_map[latency.first].second->name(), "NA"});
    }

    if (total_packets_received)
        avg_stats.push_back({"total latency", std::to_string(total_latency_sum.to_seconds()/total_packets_received)}); 
    else
        avg_stats.push_back({"total latency", "NA"});
    recorder::print_average_stats(name(), avg_stats);
}


int sink::set_property(std::string name, std::string value) {
    if (strcmp(name.c_str(), "throughput") == 0) {
        throughput.set(atof(value.c_str()));

        MODEL_REPORT(SC_HIGH) << "Setting throughput to " << throughput << std::endl;
        create_distribution();
    } else {
        SC_REPORT_WARNING("Model", ("Unknown property: " + name).c_str());
        return -1;
    }

    return 0;
}

sink::sink(sc_module_name name, double throughput)
: faas_module(name)
, throughput("throughput", throughput, file_prefix)
, socket("socket") {
    MODEL_REPORT(SC_MEDIUM) << "Constructing sink module" << std::endl;
    module_map.emplace_back(FAAS_SINK, this);

    generator.seed(time(NULL) + module_map.size());

    socket.register_b_transport(this, &sink::packet_received);
    set_module_done(true);
}

sink::~sink() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing sink module" << std::endl;
}
