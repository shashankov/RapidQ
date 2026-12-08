#include "pipelined_server.h"
#include <list>

void pipelined_server::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "trans delay = " << delay << std::endl;

    wait(delay);
    delay = SC_ZERO_TIME;

    // Need to wait for previous transaction to complete
    while (ongoing_transactions_count >= pipeline_latency + 1) {
        wait(transaction_done);
    }
    ongoing_transactions_count++;

    while (transaction_in_progress) {
        wait(transaction_ready);
    }

    set_module_done(false);

    tlm::tlm_generic_payload* current_transaction;
    // Copy the transaction to be sent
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

    utilization_recorder.record_event(sc_time_stamp(), (uint64_t) 1);

    trace_extension *trace_ext;
    trans.get_extension(trace_ext);
    sc_core::sc_time latency;
    if (trace_ext && trace_ext->params.find(module_id) != trace_ext->params.end()) {
        latency = sc_core::sc_time::from_seconds(trace_ext->params[module_id]);
    } else {
        latency = sc_core::sc_time::from_seconds((*distribution)(generator));
    }
    wait(latency);
    utilization_recorder.record_event(sc_time_stamp(), (uint64_t) 0);
    ongoing_transactions.notify(*current_transaction, sc_core::sc_time::from_seconds(pipeline_latency));
    if (busy.bind_count() != 0) busy->write(false);

    transaction_in_progress = false;
    transaction_ready.notify(SC_ZERO_TIME);

    trans.set_response_status(tlm::TLM_OK_RESPONSE);
}

void pipelined_server::send_process() {
    sc_core::sc_event& transaction_ready = ongoing_transactions.get_event();

    while (true) {
        wait(transaction_ready);

        tlm::tlm_generic_payload* current_transaction;

        while((current_transaction = ongoing_transactions.get_next_transaction()) != nullptr) {
            sc_core::sc_time delay = SC_ZERO_TIME;
            MODEL_REPORT(SC_DEBUG) << "Send trans delay = " << delay << std::endl;

            backpressure_recorder.record_event(sc_time_stamp(), (uint64_t) 1);
            current_transaction->set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);
            initiator->b_transport(*current_transaction, delay);

            wait(delay);
            backpressure_recorder.record_event(sc_time_stamp(), (uint64_t) 0);
            throughput_recorder.record_event(sc_time_stamp(), (uint64_t) 1);
            if (!transaction_in_progress) if (busy.bind_count() != 0) busy->write(false);
            ongoing_transactions_count--;

            if (current_transaction->has_mm()) {
                current_transaction->release();
            } else {
                delete[] current_transaction->get_data_ptr();
                delete current_transaction;
            }

            transaction_done.notify();
        }
        if (ongoing_transactions_count == 0 && !transaction_in_progress) {
            set_module_done(true);
        }
    }
}

void pipelined_server::start_of_simulation() {
    set_module_done(true);
    if (rapidq::is_graph_on() && n) initiator.get_target_module()->make_edge(n);
}

void pipelined_server::end_of_simulation() {
    recorder::print_average_stats(name(), {
        {"throughput", std::to_string(total_packets_received/sc_time_stamp().to_seconds())}
    });

    tlm::tlm_generic_payload* transaction;
    while((transaction = ongoing_transactions.get_next_transaction()) != nullptr) {
        if (transaction->has_mm()) {
            transaction->release();
        } else {
            delete[] transaction->get_data_ptr();
            delete transaction;
        }
    }
}

int pipelined_server::set_property(std::string name, std::string value) {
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

pipelined_server::pipelined_server(sc_module_name name,
    unsigned pipeline_latency, std::string throughput)
: rapidq_module(name)
, pipeline_latency(pipeline_latency)
, utilization_recorder(this->name(), "utilization", SC_MEDIUM, recorder::data_type::TAVG)
, backpressure_recorder(this->name(), "backpressure", SC_MEDIUM, recorder::data_type::TAVG)
, throughput_recorder(this->name(), "throughput", SC_MEDIUM, recorder::data_type::SC_TIME)
, ongoing_transactions("ongoing_transactions")
, target("target", this)
, initiator("initiator", this)
, busy("busy") {
    MODEL_REPORT(SC_MEDIUM) << "Constructing pipelined_server module" << std::endl;
    set_module_type(type::RAPIDQ_PIPELINED_SERVER);

    distribution = rapidq_distribution_base::create_distribution("exponential", throughput);

    target.register_b_transport(this, &pipelined_server::packet_received);
    SC_THREAD(send_process);
    sensitive << transaction_ready;

    utilization_recorder.add_stats<uint64_t>({recorder::stat_type::TIME_AVERAGE});
    backpressure_recorder.add_stats<uint64_t>({recorder::stat_type::TIME_AVERAGE});
    throughput_recorder.add_stats<sc_time>({recorder::stat_type::THROUGHPUT});
}

pipelined_server::~pipelined_server() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing pipelined_server module" << std::endl;
    if (distribution != nullptr) delete distribution;
}
