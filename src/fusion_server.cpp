#include "fusion_server.h"
#include <list>

void fusion_server::packet_received(int socket_id, tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "trans delay = " << delay << std::endl;

    wait(delay);
    delay = SC_ZERO_TIME;

    // Need to wait for previous transaction to complete
    while (fuse_count_remaining[socket_id] == 0) {
        wait(transaction_ready_events[socket_id]);
    }

    transaction_mutex.lock();

    set_module_done(false);

    fuse_count_remaining[socket_id]--;

    total_packets_received++;

    // TODO: Merge the transactions better wrt data
    if (current_transaction == nullptr) {
        if (trans.has_mm()) {
            current_transaction = &trans;
            current_transaction->acquire();
        } else {
            current_transaction = new tlm::tlm_generic_payload;
            unsigned char* data_copy = new unsigned char[trans.get_data_length()];
            current_transaction->set_data_ptr(data_copy);
            current_transaction->deep_copy_from(trans);
        }
    } else {
        // Get RapidQ extension
        rapidq_extension *current_ext, *ext;
        current_transaction->get_extension(current_ext);
        trans.get_extension(ext);
        if (ext != nullptr && current_ext != nullptr) {
            current_ext->source_id.insert(current_ext->source_id.end(), ext->source_id.begin(), ext->source_id.end());
            current_ext->latency_recorder.insert(current_ext->latency_recorder.end(), ext->latency_recorder.begin(), ext->latency_recorder.end());
        } else if (ext != nullptr) {
            current_transaction->set_auto_extension(static_cast<rapidq_extension*>(ext->clone()));
        }
    }

    if ((fuse_count_remaining[socket_id] == 0) && (std::accumulate(fuse_count_remaining.begin(), fuse_count_remaining.end(), 0) == 0)) {
        // All required packets have been received
        // Send the transaction
        transaction_in_progress = true;
        if (busy.bind_count() != 0) busy->write(true);

        utilization_recorder.record_event(sc_time_stamp(), (uint64_t) 1);

        for (int i = 0; i < (int) all_received_events.size(); i++) {
            if (i != socket_id)
                all_received_events[i].notify(SC_ZERO_TIME);
        }
        transaction_ready.notify(sc_core::sc_time::from_seconds((*distribution)(generator)));
        transaction_mutex.unlock();
    } else {
        transaction_mutex.unlock();
        wait(all_received_events[socket_id]);
    }

    trans.set_response_status(tlm::TLM_OK_RESPONSE);
}

void fusion_server::send_process() {
    while (true) {
        wait();
        utilization_recorder.record_event(sc_time_stamp(), (uint64_t) 0);
        backpressure_recorder.record_event(sc_time_stamp(), (uint64_t) 1);

        sc_time delay = SC_ZERO_TIME;

        current_transaction->set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);
        initiator->b_transport(*current_transaction, delay);

        wait(delay);
        backpressure_recorder.record_event(sc_time_stamp(), (uint64_t) 0);

        if (busy.bind_count() != 0) busy->write(false);
        transaction_in_progress = false;
        throughput_recorder.record_event(sc_time_stamp(), (uint64_t) 1);

        if (current_transaction->has_mm()) {
            current_transaction->release();
        } else {
            delete[] current_transaction->get_data_ptr();
            delete current_transaction;
        }
        current_transaction = nullptr;

        fuse_count_remaining = fuse_count;
        for (auto& event: transaction_ready_events) {
            event.notify(SC_ZERO_TIME);
        }

        set_module_done(true);
    }
}

void fusion_server::start_of_simulation() {
    set_module_done(true);

    if (fuse_count.size() == 0) {
        fuse_count = std::vector<unsigned>(targets.size(), 1);
    } else if (fuse_count.size() != targets.size()) {
        SC_REPORT_ERROR("Model", "Length of fuse count vector must match number of targets");
    }
    fuse_count_remaining = fuse_count;
    transaction_ready_events = std::vector<sc_event>(targets.size());
    all_received_events = std::vector<sc_event>(targets.size());

    if (rapidq::is_graph_on() && n) initiator.get_target_module()->make_edge(n);
}

void fusion_server::end_of_simulation() {
    recorder::print_average_stats(name(), {
        {"throughput", std::to_string(total_packets_received/sc_time_stamp().to_seconds())}
    });

    if (current_transaction) {
        if (current_transaction->has_mm()) {
            current_transaction->release();
        } else {
            delete[] current_transaction->get_data_ptr();
            delete current_transaction;
        }
    }
}

int fusion_server::set_property(std::string name, std::string value) {
    if (strcmp(name.c_str(), "throughput") == 0) {
        MODEL_REPORT(SC_HIGH) << "Setting throughput to " << value << std::endl;
        distribution->set_param(value);
    } else if (strcmp(name.c_str(), "distribution") == 0) {
        MODEL_REPORT(SC_HIGH) << "Setting distribution to " << value << std::endl;
        replace_distribution(value);
    }  else {
        SC_REPORT_WARNING("Model", ("Unknown property: " + name).c_str());
        return -1;
    }

    return 0;
}

fusion_server::fusion_server(sc_module_name name, std::string throughput, std::vector<unsigned> fuse_count)
: rapidq_module(name)
, utilization_recorder(this->name(), "utilization", SC_MEDIUM, recorder::data_type::TAVG)
, backpressure_recorder(this->name(), "backpressure", SC_MEDIUM, recorder::data_type::TAVG)
, throughput_recorder(this->name(), "throughput", SC_MEDIUM, recorder::data_type::SC_TIME)
, fuse_count(fuse_count)
, targets("targets", this)
, initiator("initiator", this)
, busy("busy") {
    MODEL_REPORT(SC_MEDIUM) << "Constructing fusion_server module" << std::endl;
    set_module_type(type::RAPIDQ_FUSION_SERVER);

    distribution = rapidq_distribution_base::create_distribution("exponential", throughput);

    targets.register_b_transport(this, &fusion_server::packet_received);
    SC_THREAD(send_process);
    sensitive << transaction_ready;

    utilization_recorder.add_stats<uint64_t>({recorder::stat_type::TIME_AVERAGE});
    backpressure_recorder.add_stats<uint64_t>({recorder::stat_type::TIME_AVERAGE});
    throughput_recorder.add_stats<sc_time>({recorder::stat_type::THROUGHPUT});
}

fusion_server::~fusion_server() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing fusion_server module" << std::endl;
    if (distribution != nullptr) delete distribution;
}
