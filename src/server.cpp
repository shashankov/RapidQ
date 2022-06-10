#include "server.h"
#include <list>

void server::create_distribution() {
    // Initialize distribution
    double p = throughput;

    MODEL_REPORT(SC_DEBUG) << "Setting up distribution p = " << p << std::endl;

    if (distribution != nullptr) {
        delete distribution;
    }
    distribution = new std::exponential_distribution<double>(p);

    if (p == 0 && busy.bind_count() == 0) {
        busy->write(true);
    }
        
}

void server::start_of_simulation() {
    // Initialize distribution
    create_distribution();
}

void server::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "trans delay = " << delay << std::endl;

    wait(delay);
    delay = SC_ZERO_TIME;

    // Need to wait for previous transaction to complete
    if (transaction_in_progress) {
        wait(transaction_done);
    }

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

    transaction_ready.notify(sc_core::sc_time::from_seconds((*distribution)(generator)));
    trans.set_response_status(tlm::TLM_OK_RESPONSE);
}

void server::send_process() {
    while (true) {
        wait();

        sc_time delay = SC_ZERO_TIME;

        current_transaction->set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);
        initiator->b_transport(*current_transaction, delay);

        wait(delay);

        if (busy.bind_count() != 0) busy->write(false);
        transaction_in_progress = false;

        if (current_transaction->has_mm()) {
            current_transaction->release();
        } else {
            delete current_transaction->get_data_ptr();
            delete current_transaction;
        }
        current_transaction = nullptr;
        
        transaction_done.notify();
    }
}

void server::end_of_simulation() {
    recorder::print_average_stats(name(), {
        {"throughput", std::to_string(total_packets_received/sc_time_stamp().to_seconds())}
    });

    if (current_transaction) {
        if (current_transaction->has_mm()) {
            current_transaction->release();
        } else {
            delete current_transaction->get_data_ptr();
            delete current_transaction;
        }
    }
}


int server::set_property(std::string name, std::string value) {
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

server::server(sc_module_name name, double throughput)
: faas_module(name)
, throughput("throughput", throughput, file_prefix)
, target("target")
, initiator("initiator")
, busy("busy") {
    MODEL_REPORT(SC_MEDIUM) << "Constructing server module" << std::endl;
    module_map.emplace_back(FAAS_SERVER, this);

    generator.seed(time(NULL) + module_map.size());

    target.register_b_transport(this, &server::packet_received);
    SC_THREAD(send_process);
    sensitive << transaction_ready;
}

server::~server() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing server module" << std::endl;
}
