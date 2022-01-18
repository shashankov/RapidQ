#include "trace.h"
#include "report.h"

#include <cstring>

using namespace sc_core;
using namespace std;

void trace::trace_process() {
    char *saveptr;
    char *token;

    while (!file.eof()) {
        file.getline(line, 256);
        line_number++;

        for (char* str = line; ; str = nullptr) {
            token = strtok_r(str, " ", &saveptr);
        }
    }
}

trace::trace(sc_core::sc_module_name name, const char *file_name)
: sc_core::sc_module(name),
  file(file_name) {
    SC_THREAD(trace_process);

    // Check if file is open
    if (file.is_open()) {
        MODEL_REPORT(SC_ERROR) << "Could not open trace file: " << file_name << endl;
    }

}
