#include "../include/CarsAppStatistic.h"
#include <csignal>
extern volatile sig_atomic_t keepRunning;

// Constructor
CarsAppStatistic::CarsAppStatistic()
    : pkts_timestamps_buffer(std::make_unique<std::stringstream>()),
      state_transfer_time_buffer(std::make_unique<std::stringstream>()) {
    *pkts_timestamps_buffer << "start,end,duration_ns\n";
    *state_transfer_time_buffer << "state_prepare_started_at,state_prepare_finished_at,state_transfer_started_at,state_transfer_endeded_at,duration,states_batches_count,states_sent_count\n";
    app_start_time = steady_clock::now();
}

// Constructor
CarsAppStatistic::CarsAppStatistic(std::string subfolder, int duration)
    : pkts_timestamps_buffer(std::make_unique<std::stringstream>()),
      state_transfer_time_buffer(std::make_unique<std::stringstream>()) {
      sub_folder = subfolder;
    *pkts_timestamps_buffer << "timestamp,end,duration_ns\n";
    *state_transfer_time_buffer << "state_prepare_started_at,state_prepare_finished_at,state_transfer_started_at,state_transfer_endeded_at,duration,states_batches_count,states_sent_count\n";
    app_start_time = steady_clock::now();
}
// Destructor
CarsAppStatistic::~CarsAppStatistic() {
    std::cout << "Destroying CarsAppStatistic object..." << std::endl;

//    try {
//         writeCSV(); // Ensure data is saved before destruction
//    } catch (const std::exception &e) {
//        std::cerr << "Exception in destructor: " << e.what() << std::endl;
//    } catch (...) {
//        std::cerr << "Unknown exception in destructor." << std::endl;
//    }

    std::cout << "CarsAppStatistic object destroyed." << std::endl;
}


// struct timeval state_prepare_started_at,state_prepare_finished_at,state_transfer_started_at,state_transfer_endeded_at;

void CarsAppStatistic::addTransferTime(long state_prepare_started_at, long state_prepare_finished_at,long state_transfer_started_at,long state_transfer_endeded_at ,int states_batches_count, int states_sent_count) {
    if (!state_transfer_time_buffer || state_transfer_time_buffer->str().empty()) {
        *state_transfer_time_buffer << "state_prepare_started_at,state_prepare_finished_at,state_transfer_started_at,state_transfer_endeded_at,duration,states_batches_count,states_sent_count\n";
    }
    *state_transfer_time_buffer << state_prepare_started_at << ","
                                << state_prepare_finished_at << ","
                                << state_transfer_started_at << ","
                                << state_transfer_endeded_at << ","
                                << (state_transfer_endeded_at-state_transfer_started_at) << "," << states_batches_count << ","
                                << states_sent_count << "\n";
}
int pkts_timestam_count=0;
void CarsAppStatistic::addPktTimeStamp(long start_timestamp, long end_timestamp) {
    if (!pkts_timestamps_buffer || pkts_timestamps_buffer->str().empty()) {
        *pkts_timestamps_buffer << "start_timestamp,end_timestamp,duration_ns\n";
    }
    *pkts_timestamps_buffer << start_timestamp << ","
                                << end_timestamp<< ","
                                << end_timestamp-start_timestamp
                                << "\n";
    pkts_timestam_count++;
    // if(pkts_timestam_count == max_pkt_befor_stop) {
    //                                 writeCSV();
    //                             }
}

std::string getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto epoch = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    return std::to_string(epoch);
}

void CarsAppStatistic::writeCSV() {
    std::filesystem::path dir = "results/exp_" + std::to_string(experiment_id);
      if(sub_folder != ""){
          dir = "results/exp_" + std::to_string(experiment_id)+"/" + sub_folder;
        }

    if (!std::filesystem::exists(dir)) {
        if (std::filesystem::create_directories(dir)) {
            std::cout << "Directories created successfully: " << dir << std::endl;
        } else {
            std::cerr << "Failed to create directories: " << dir << std::endl;
        }
    } else {
        std::cout << "Directory already exists: " << dir << std::endl;
    }

    std::string timestamp = getCurrentTimestamp();

    // Write the transfer time
    if (state_transfer_time_buffer || !state_transfer_time_buffer->str().empty()) {
        writeToFile(dir / (timestamp +"_state_transfer.csv"), *state_transfer_time_buffer);
    }
    // Write the prediction error
    if (pkts_timestamps_buffer || !pkts_timestamps_buffer->str().empty()) {
        writeToFile(dir / (timestamp +"_pkts_timestamps.csv"), *pkts_timestamps_buffer);
    }
    keepRunning = 0;

}

// Getters
int CarsAppStatistic::getExperimentId() const { return experiment_id; }



// Setters
void CarsAppStatistic::setExperimentId(int id) {
        experiment_id = id;
        // max_pkt_befor_stop=15000;
    }
    // Setters
void CarsAppStatistic::setExperimentDuration(int duration) {
            exp_duration = duration;
        }
void CarsAppStatistic::checkStopCondition() {
        if(is_stopping){
            return;
        }
        steady_clock::time_point current_time = steady_clock::now();
        // Calculate the elapsed time
        long elapsed_time = duration_cast<seconds>(current_time - app_start_time).count();
        if(elapsed_time>=exp_duration) {
            is_stopping=true;
            std::cout<< "reached max_pkt_befor_stop: "<< max_pkt_befor_stop << "elapsed: "<< elapsed_time <<std::endl;
            writeCSV();
        }
    }

// Private helper method
void CarsAppStatistic::writeToFile(const std::filesystem::path &file_path, std::stringstream &buffer) {
    if (std::filesystem::remove(file_path)) {
        std::cout << "File deleted successfully: " << file_path << std::endl;
    } else {
        std::cout << "File does not exist: " << file_path << std::endl;
    }

    std::ofstream file(file_path, std::ios::app);
    if (file.is_open()) {
        file << buffer.str();
        buffer.str("");   // Clear the contents of the buffer
        buffer.clear();   // Reset the state flags
        std::cout << "Data written to " << file_path << std::endl;
    } else {
        std::cerr << "Unable to open file: " << file_path << std::endl;
    }
}
