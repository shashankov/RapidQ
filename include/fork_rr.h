#pragma once

#include "fork.h"

class fork_rr: public fork {
private:
    unsigned curr_id = 0;

    unsigned get_socket();

public:
    SC_HAS_PROCESS(fork_rr);

    fork_rr(sc_core::sc_module_name name, unsigned num_sockets = 2);
};
