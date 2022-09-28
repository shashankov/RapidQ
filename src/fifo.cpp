#include "fifo.h"

void fifo::packet_received(tlm::tlm_generic_payload& trans, sc_time& delay) {
    MODEL_REPORT(SC_DEBUG) << "Receive trans delay = " << delay << " capacity = " << pkt_fifo.size() << std::endl;

    if (fifo_capacity == 0) {
        initiator->b_transport(trans, delay);
        return;
    }

    // FIFO needs synchronization to reorder packets
    // Using blocking transactions a wait becomes necessary
    wait(delay);
    delay = SC_ZERO_TIME;

    // If FIFO is full, wait until it is not full
    if (pkt_fifo.size() == fifo_capacity) {
        wait(not_full);
    }

    // Copy the transaction to the FIFO
    tlm::tlm_generic_payload* trans_copy;
    if (trans.has_mm()) {
        trans_copy = &trans;
        trans_copy->acquire();
    } else {
        trans_copy = new tlm::tlm_generic_payload;
        unsigned char* data_copy = new unsigned char[trans.get_data_length()];
        trans_copy->set_data_ptr(data_copy);
        trans_copy->deep_copy_from(trans);
    }

    unsigned fifo_size = pkt_fifo.size();
    queue_mutex.lock();

    // Push transaction pointer into the FIFO (remember to delete it)
    pkt_fifo.push(trans_copy);

    // If the FIFO was empty before the arrival of this packet
    if (pkt_fifo.size() == 1) {
        // Notify that the FIFO is not empty anymore
        not_empty.notify();
    } else if (pkt_fifo.size() == fifo_capacity) {
        // Notify that the FIFO is full
        full.write(1);
    }

    queue_mutex.unlock();

    occupancy_recorder.record_event(sc_time_stamp(),
        std::to_string(fifo_size));
    occupancy_area += (sc_time_stamp() - prev_event_time).to_seconds() * fifo_size;
    prev_event_time = sc_time_stamp();

    trans.set_response_status(tlm::TLM_OK_RESPONSE);
}

void fifo::send_process() {
    while (true) {
        // Wait for FIFO to be not empty
        wait();
        set_module_done(false);

        // Send all packets still in the FIFO
        while(!pkt_fifo.empty()) {
            sc_time delay = SC_ZERO_TIME;

            tlm::tlm_generic_payload* curr_pkt = pkt_fifo.front();
            curr_pkt->set_response_status(tlm::TLM_INCOMPLETE_RESPONSE);
            initiator->b_transport(*curr_pkt, delay);  // Blocking transport call

            MODEL_REPORT(SC_DEBUG) << "Send trans delay = " << delay << " capacity = "
                << pkt_fifo.size() << std::endl;

            // Synchronize for packet pop from FIFO necessary for
            // correct calculation of occupancy of FIFO
            wait(delay);

            if (!curr_pkt->has_mm()) {
                // Delete the transaction pointer
                delete curr_pkt->get_data_ptr();
                delete curr_pkt;
            } else {
                curr_pkt->release();
            }

            unsigned fifo_size = pkt_fifo.size();
            queue_mutex.lock();

            pkt_fifo.pop();

            // Notify that the FIFO is not full anymore
            full.write(0);
            not_full.notify(SC_ZERO_TIME);

            queue_mutex.unlock();

            // occupancy_recorder.record_event(sc_time_stamp(),
                // std::to_string(fifo_size - 1));

            occupancy_area += (sc_time_stamp() - prev_event_time).to_seconds() * fifo_size;
            prev_event_time = sc_time_stamp();
        }

        set_module_done(true);
    }
}

void fifo::start_of_simulation() {
    if (faas::is_graph_on()) Agedge_t *e = agedge(faas::g, n, initiator.get_target_module()->get_node(), 0, 1);
}

void fifo::end_of_simulation() {
    occupancy_area += (sc_time_stamp() - prev_event_time).to_seconds() * pkt_fifo.size();
    recorder::print_average_stats(name(), {
        {"occupancy", std::to_string(occupancy_area/sc_time_stamp().to_seconds())},
    });

    while(!pkt_fifo.empty()) {
        tlm::tlm_generic_payload* curr_pkt = pkt_fifo.front();
        if (!curr_pkt->has_mm()) {
            // Delete the transaction pointer
            delete curr_pkt->get_data_ptr();
            delete curr_pkt;
        } else {
            curr_pkt->release();
        }
        pkt_fifo.pop();
    }
}

fifo::fifo(sc_core::sc_module_name name, long fifo_capacity)
: faas_module(name)
, fifo_capacity("fifo_capacity", fifo_capacity, file_prefix)
, occupancy_recorder(file_prefix, "occupancy", SC_HIGH)
, full((std::string(name) + "_full").c_str())
, target("target", this)
, initiator("initiator", this) {
    MODEL_REPORT(SC_MEDIUM) << "Constructing fifo module" << std::endl;
    module_map.emplace_back(type::FAAS_FIFO, this);

    target.register_b_transport(this, &fifo::packet_received);

    SC_THREAD(send_process);
    sensitive << not_empty;

    full.initialize(0);
    set_module_done(true);
}

fifo::~fifo() {
    MODEL_REPORT(SC_MEDIUM) << "Destructing fifo module" << std::endl;
}
