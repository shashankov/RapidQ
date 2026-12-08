#include "sink.h"
#include <list>

void sink::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "trans delay = " << delay << std::endl;
    set_module_done(false);

    trace_extension *trace_ext;
    trans.get_extension(trace_ext);
    sc_core::sc_time latency;
    if (trace_ext && trace_ext->params.find(module_id) != trace_ext->params.end()) {
        latency = sc_core::sc_time::from_seconds(trace_ext->params[module_id]);
    } else {
        latency = sc_core::sc_time::from_seconds((*distribution)(generator));
    }

    // PROBABLE BUG: What happens when multiple packets arrive out of order?
    // Can't use PEQ since using a blocking interface
    if (next_free_time > sc_time_stamp() + delay) {
        delay = next_free_time - sc_time_stamp();
        next_free_time += latency;
    } else {
        next_free_time = sc_time_stamp() + delay + latency;
    }
    utilization_recorder.record_event(sc_time_stamp() + delay, (uint64_t) 1);
    utilization_recorder.record_event(next_free_time, (uint64_t) 0);
    throughput_recorder.record_event(next_free_time, (uint64_t) 1);

    rapidq_extension* ext;
    trans.get_extension(ext);
    if (ext) {
        char msg[256];
        sprintf(msg, "%s,%d", this->name(),
            ext->transaction_id);

        for (auto& latency_recorder : ext->latency_recorder) {
            latency_recorder->record_event(next_free_time, (next_free_time -
                ext->birth_time).to_seconds(), msg);
        }

        for (auto& source_id : ext->source_id) {
            if (latency_recorders.find(source_id) == latency_recorders.end()) {
                latency_recorders[source_id] = new recorder(this->name(), "latency from source " + std::to_string(source_id), SC_DEBUG, recorder::data_type::SC_TIME);
                latency_recorders[source_id]->add_stats<sc_time>({recorder::stat_type::SUM, recorder::stat_type::MEAN});
            }
            latency_recorders[source_id]->record_event(sc_time_stamp(), next_free_time - ext->birth_time);
        }
        total_latency_recorder.record_event(sc_time_stamp(), next_free_time - ext->birth_time);
    }

    set_module_done(true);
    total_packets_received++;
    trans.set_response_status(tlm::TLM_OK_RESPONSE);
}

void sink::end_of_simulation() {
    // std::list<std::pair<std::string, std::string>> avg_stats = {
    //     {"throughput", std::to_string(total_packets_received/next_free_time.to_seconds())}
    // };

    // sc_core::sc_time total_latency_sum = SC_ZERO_TIME;
    // for (auto& latency : latency_sum) {
    //     total_latency_sum += latency.second.second;
    //     if (latency.second.first) {
    //         avg_stats.push_back({std::string("latency from ") + rapidq_module::module_map[latency.first].second->name(), std::to_string(latency.second.second.to_seconds()/latency.second.first)});
    //         avg_stats.push_back({std::string("packets from ") + rapidq_module::module_map[latency.first].second->name(), std::to_string(latency.second.first)});
    //     }
    //     else
    //         avg_stats.push_back({std::string("latency from ") + rapidq_module::module_map[latency.first].second->name(), "NA"});
    // }

    // if (total_packets_received) {
    //     avg_stats.push_back({"total latency", std::to_string(total_latency_sum.to_seconds()/total_packets_received)});
    //     avg_stats.push_back({std::string("total packets"), std::to_string(total_packets_received)});
    // }
    // else
    //     avg_stats.push_back({"total latency", "NA"});
    // recorder::print_average_stats(name(), avg_stats);
}


int sink::set_property(std::string name, std::string value) {
    if (strcmp(name.c_str(), "throughput") == 0) {
        MODEL_REPORT(SC_HIGH) << "Setting throughput to " << value << std::endl;
        distribution->set_param(value);
    } else if (strcmp(name.c_str(), "distribution") == 0) {
        MODEL_REPORT(SC_HIGH) << "Setting distribution to " << value << std::endl;
        replace_distribution(value);
    } else {
        SC_REPORT_WARNING("Model", ("Unknown property: " + name).c_str());
        return -1;
    }

    return 0;
}

sink::sink(sc_module_name name, std::string throughput)
: rapidq_module(name)
, total_latency_recorder(this->name(), "total latency", SC_DEBUG, recorder::data_type::SC_TIME)
, utilization_recorder(this->name(), "utilization", SC_MEDIUM, recorder::data_type::TAVG)
, throughput_recorder(this->name(), "throughput", SC_MEDIUM, recorder::data_type::SC_TIME)
, socket("socket", this) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing sink module" << std::endl;
    set_module_type(type::RAPIDQ_SINK);

    distribution = rapidq_distribution_base::create_distribution("exponential", throughput);

    socket.register_b_transport(this, &sink::packet_received);

    total_latency_recorder.add_stats<sc_time>({recorder::stat_type::SUM, recorder::stat_type::MEAN});
    utilization_recorder.add_stats<uint64_t>({recorder::stat_type::TIME_AVERAGE});
    throughput_recorder.add_stats<sc_time>({recorder::stat_type::THROUGHPUT});

    set_module_done(true);
}

sink::~sink() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing sink module" << std::endl;
    for (auto &entry : latency_recorders) {
        delete entry.second;
    }
    latency_recorders.clear();
    delete distribution;
}
