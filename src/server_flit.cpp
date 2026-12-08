#include "server_flit.h"
#include <list>

void server_flit::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "trans delay = " << delay << std::endl;

    wait(delay);
    delay = SC_ZERO_TIME;

    // Need to wait for previous transaction to complete and cooldown to expire
    while (transaction_in_progress || sc_time_stamp() < next_free_time) {
        if (transaction_in_progress) {
            wait(transaction_done);
        } else {
            wait(next_free_time - sc_time_stamp());
        }
    }

    set_module_done(false);

    // Copy the transaction to be sent
    if (current_transaction) {
        if (current_transaction->has_mm()) {
            current_transaction->release();
        } else {
            delete[] current_transaction->get_data_ptr();
            delete current_transaction;
        }
        current_transaction = nullptr;
    }

    if (trans.has_mm()) {
        current_transaction = &trans;
        current_transaction->acquire();
    } else {
        current_transaction = new tlm::tlm_generic_payload;
        unsigned char* data_copy = new unsigned char[trans.get_data_length()];
        current_transaction->set_data_ptr(data_copy);
        current_transaction->deep_copy_from(trans);
    }

    // if (next_free_time > sc_time_stamp() + delay) {
    //     delay = next_free_time - sc_time_stamp();
    //     next_free_time += sc_core::sc_time::from_seconds((*distribution)(generator));
    // } else {
    //     next_free_time = sc_time_stamp() + delay + sc_core::sc_time::from_seconds((*distribution)(generator));
    // }

    total_packets_received++;
    transaction_in_progress = true;
    if (busy.bind_count() != 0) busy->write(true);

    transaction_ready.notify(SC_ZERO_TIME);
    trans.set_response_status(tlm::TLM_OK_RESPONSE);
}

void server_flit::send_process() {
    while (true) {
        wait();
        backpressure_recorder.record_event(sc_time_stamp(), (uint64_t) 1);

        sc_time delay = SC_ZERO_TIME;

        current_transaction->set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);

        trace_extension *trace_ext;
        current_transaction->get_extension(trace_ext);
        sc_core::sc_time latency;
        if (trace_ext && trace_ext->params.find(module_id) != trace_ext->params.end()) {
            latency = sc_core::sc_time::from_seconds(trace_ext->params[module_id]);
        } else {
            latency = sc_core::sc_time::from_seconds((*distribution)(generator));
        }
        initiator->b_transport(*current_transaction, delay);

        wait(delay);
        next_free_time = sc_time_stamp() + latency;
        backpressure_recorder.record_event(sc_time_stamp(), (uint64_t) 0);
        utilization_recorder.record_event(sc_time_stamp(), (uint64_t) 1);
        utilization_recorder.record_event(next_free_time, (uint64_t) 0);

        if (busy.bind_count() != 0) busy->write(false);
        transaction_in_progress = false;
        throughput_recorder.record_event(sc_time_stamp(), (uint64_t) 1);

        // if (current_transaction->has_mm()) {
        //     current_transaction->release();
        // } else {
        //     delete current_transaction->get_data_ptr();
        //     delete current_transaction;
        // }
        // current_transaction = nullptr;

        transaction_done.notify(SC_ZERO_TIME);
        if (latency <= SC_ZERO_TIME) {
            set_module_done(true);
        } else {
            cooldown_done.cancel();
            cooldown_done.notify(latency);
        }
    }
}

void server_flit::cooldown_expired() {
    if (!transaction_in_progress && sc_time_stamp() >= next_free_time) {
        set_module_done(true);
    }
}

void server_flit::start_of_simulation() {
    set_module_done(true);

    if (rapidq::is_graph_on() && n) initiator.get_target_module()->make_edge(n);
}

void server_flit::end_of_simulation() {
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

int server_flit::set_property(std::string name, std::string value) {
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

server_flit::server_flit(sc_module_name name, std::string throughput)
: rapidq_module(name)
, utilization_recorder(this->name(), "utilization", SC_MEDIUM, recorder::data_type::TAVG)
, backpressure_recorder(this->name(), "backpressure", SC_MEDIUM, recorder::data_type::TAVG)
, throughput_recorder(this->name(), "throughput", SC_MEDIUM, recorder::data_type::SC_TIME)
, target("target", this)
, initiator("initiator", this)
, busy("busy") {
    MODEL_REPORT(SC_MEDIUM) << "Constructing server_flit module" << std::endl;
    set_module_type(type::RAPIDQ_SERVER);

    distribution = rapidq_distribution_base::create_distribution("exponential", throughput);

    target.register_b_transport(this, &server_flit::packet_received);
    SC_THREAD(send_process);
    sensitive << transaction_ready;

    SC_METHOD(cooldown_expired);
    sensitive << cooldown_done;
    dont_initialize();

    utilization_recorder.add_stats<uint64_t>({recorder::stat_type::TIME_AVERAGE});
    backpressure_recorder.add_stats<uint64_t>({recorder::stat_type::TIME_AVERAGE});
    throughput_recorder.add_stats<sc_time>({recorder::stat_type::THROUGHPUT});
}

server_flit::~server_flit() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing server_flit module" << std::endl;
    if (distribution != nullptr) delete distribution;
}
