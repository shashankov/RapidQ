#pragma once

#include "fork.h"

class fork_overflow: public fork {
private:
    unsigned get_socket();

public:
    SC_HAS_PROCESS(fork_overflow);

    fork_overflow(sc_core::sc_module_name name, unsigned num_sockets = 2);
};
