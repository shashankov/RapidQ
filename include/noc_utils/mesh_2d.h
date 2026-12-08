#pragma once

// Needed for the simple_target_socket
#define SC_INCLUDE_DYNAMIC_PROCESSES

#include "rapidq_module.h"
#include "noc_utils/router.h"
using namespace sc_core;
using namespace sc_dt;

#include "tlm.h"
#include "rapidq_sockets.h"

#include <iostream>
#include <deque>
// using namespace std;

class mesh_2d: public rapidq_module {
    class mesh_router: public router {
        unsigned num_rows, num_cols, row_id, col_id;

        enum direction_t {
            NORTH,
            SOUTH,
            WEST ,
            EAST
        };

        static unsigned calculate_num_io(unsigned num_rows, unsigned num_cols, unsigned row_id, unsigned col_id) {
            unsigned num_io = 5;
            if ((row_id == 0) || (row_id == num_rows - 1)) {
                num_io--;
            }
            if ((col_id == 0) || (col_id == num_cols - 1)) {
                num_io--;
            }
            return num_io;
        }

        static unsigned calculate_port(unsigned num_rows, unsigned num_cols, unsigned row_id, unsigned col_id, direction_t dir) {
            unsigned port = 1;
            if (dir == NORTH)
                return port;
            if (row_id != 0)
                port++;

            if (dir == EAST)
                return port;
            if (col_id != num_cols - 1)
                port++;

            if (dir == SOUTH)
                return port;
            if (row_id != num_rows - 1)
                port++;

            return port;
        }

        static std::vector<unsigned> generate_table(unsigned num_rows, unsigned num_cols, unsigned row_id, unsigned col_id) {
            unsigned num_routers = num_rows * num_cols;
            std::vector<unsigned> table(num_routers, 0);
            for (unsigned i = 0; i < num_rows; i++) {
                for (unsigned j = 0; j < num_cols; j++) {
                    if (j == col_id) {
                        if (i == row_id)
                            table[i * num_cols + j] = 0;
                        else if (i < row_id)
                            table[i * num_cols + j] = calculate_port(num_rows, num_cols, row_id, col_id, NORTH);
                        else
                            table[i * num_cols + j] = calculate_port(num_rows, num_cols, row_id, col_id, SOUTH);
                    }
                    else if (j < col_id)
                        table[i * num_cols + j] = calculate_port(num_rows, num_cols, row_id, col_id, WEST);
                    else
                        table[i * num_cols + j] = calculate_port(num_rows, num_cols, row_id, col_id, EAST);
                }
            }

            return table;
        }

    public:
        rapidq_initiator_socket<> *north_out, *south_out, *west_out, *east_out;
        rapidq_target_socket<> *north_in, *south_in, *west_in, *east_in;
        sc_core::sc_out<bool> *north_buffer, *south_buffer, *west_buffer, *east_buffer;

        mesh_router(sc_core::sc_module_name name, unsigned noc_id, unsigned num_rows, unsigned num_cols,
            unsigned row_id, unsigned col_id, unsigned buffer_capacity, double delay)
            : router(name, noc_id,
                generate_table(num_rows, num_cols, row_id, col_id),
                calculate_num_io(num_rows, num_cols, row_id, col_id),
                calculate_num_io(num_rows, num_cols, row_id, col_id),
                buffer_capacity, delay)
            , num_rows(num_rows)
            , num_cols(num_cols)
            , row_id(row_id)
            , col_id(col_id) {

            north_in = south_in = west_in = east_in = nullptr;
            north_out = south_out = west_out = east_out = nullptr;
            if (row_id != 0) {
                north_in = &targets[calculate_port(num_rows, num_cols, row_id, col_id, NORTH)];
                north_out = &initiators[calculate_port(num_rows, num_cols, row_id, col_id, NORTH)];
                north_buffer = &buffer_full[calculate_port(num_rows, num_cols, row_id, col_id, NORTH)];
            }

            if (row_id != num_rows - 1) {
                south_in = &targets[calculate_port(num_rows, num_cols, row_id, col_id, SOUTH)];
                south_out = &initiators[calculate_port(num_rows, num_cols, row_id, col_id, SOUTH)];
                south_buffer = &buffer_full[calculate_port(num_rows, num_cols, row_id, col_id, SOUTH)];
            }

            if (col_id != 0) {
                west_in = &targets[calculate_port(num_rows, num_cols, row_id, col_id, WEST)];
                west_out = &initiators[calculate_port(num_rows, num_cols, row_id, col_id, WEST)];
                west_buffer = &buffer_full[calculate_port(num_rows, num_cols, row_id, col_id, WEST)];
            }

            if (col_id != num_cols - 1) {
                east_in = &targets[calculate_port(num_rows, num_cols, row_id, col_id, EAST)];
                east_out = &initiators[calculate_port(num_rows, num_cols, row_id, col_id, EAST)];
                east_buffer = &buffer_full[calculate_port(num_rows, num_cols, row_id, col_id, EAST)];
            }
        }
    };

    std::deque<mesh_router> routers;

    void end_of_elaboration();
    void start_of_simulation();

    unsigned depth;
    Agraph_t *sub_graph;
public:
    mesh_2d(sc_core::sc_module_name name, unsigned num_rows = 2, unsigned num_cols = 2,
        unsigned buffer_capacity = -1, double delay = -1);
    ~mesh_2d();

    sc_vector<rapidq_target_socket<>> targets;
    sc_vector<rapidq_initiator_socket<>> initiators;
    sc_vector<sc_core::sc_out<bool>> buffer_full;

    sc_vector<sc_core::sc_signal<bool, SC_MANY_WRITERS>> buffer_full_signals;
};
