#include <iostream>
#include <fstream>
#include <unordered_map>
#include <sstream>
#include <vector>
using namespace std;

vector<string> trace_fields;

void parse_line(std::ifstream &trace_file, std::unordered_map<std::string, double> &packet_data) {
    std::string line;
    std::getline(trace_file, line);
    std::stringstream ss(line);
    std::string field;

    int i = 0;
    while (std::getline(ss, field, ',')) {
        packet_data[trace_fields[i]] = std::stod(field);
        i++;
    }
}

int main(int argc, char* argv[]) {
    ifstream trace_file(argv[1]);

    // Read header from trace file csv into trace_fields
    std::string line;
    std::getline(trace_file, line);
    std::stringstream ss(line);
    std::string field;
    while (std::getline(ss, field, ',')) {
        trace_fields.push_back(field);
    }

    uint64_t ticks = 0, num_dropped = 0;

    uint64_t fifo_occupancy = 0, curr_packet_size = 0;
    uint64_t max_fifo_occupancy = 0;

    const uint64_t fifo_capacity = 1024 * 128 / 64;
    const uint64_t overflow_threshold = 184;

    std::unordered_map<std::string, double> packet_data;

    bool is_dropped = false;

    while (trace_file.good()) {
        parse_line(trace_file, packet_data);
        curr_packet_size = packet_data["packet_size"];
        if (packet_data["pg_rules"] != 0 && ((fifo_occupancy + curr_packet_size) > (fifo_capacity - overflow_threshold))) {
            num_dropped++;
            is_dropped = true;
        } else {
            is_dropped = false;
        }

        while (curr_packet_size != 0) {
            curr_packet_size -= 256/64;
            if (packet_data["pg_rules"] != 0 && !is_dropped) {
                fifo_occupancy += 256/64;
            }
            max_fifo_occupancy = max(max_fifo_occupancy, fifo_occupancy);
            if (fifo_occupancy != 0) {
                fifo_occupancy -= 128/64;
            }
            ticks++;
        }
    }

    while (curr_packet_size != 0 || fifo_occupancy != 0) {
        if (curr_packet_size != 0)
            curr_packet_size -= 256/64;
        if (fifo_occupancy != 0) {
            fifo_occupancy -= 128/64;
        }
        ticks++;
    }
    cout << endl;

    cout << "Ticks: " << ticks << endl;
    cout << "Time at 400MHz: " << ticks/400000.0 << " ms" << endl;
    cout << "Max FIFO Occupancy: " << max_fifo_occupancy*64/128 << endl;
    cout << "Num Packets Dropped: " << num_dropped << endl;
}
