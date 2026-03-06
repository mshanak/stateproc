#include "../../include/RoboticsAppStatistic.h"
#include <csignal>
extern volatile sig_atomic_t keepRunning;

// Constructor
RoboticsAppStatistic::RoboticsAppStatistic()
    : prediction_buffer(std::make_unique<std::stringstream>()),
    deadband_thresholds_buffer(std::make_unique<std::stringstream>()),
      state_transfer_time_buffer(std::make_unique<std::stringstream>()) {
    *prediction_buffer << "timestamp,prediction_error,RobotID\n";
    *state_transfer_time_buffer << "start_timestamp,end_timestamp,duration,states_batches_count,states_sent_count\n";
    *deadband_thresholds_buffer << "timestamp,threshold,RobotID\n";
    app_start_time = steady_clock::now();
}

// Constructor
RoboticsAppStatistic::RoboticsAppStatistic(std::string subfolder)
    : prediction_buffer(std::make_unique<std::stringstream>()),
    deadband_thresholds_buffer(std::make_unique<std::stringstream>()),
      state_transfer_time_buffer(std::make_unique<std::stringstream>()) {
      sub_folder = subfolder;
    *prediction_buffer << "timestamp,prediction_error,RobotID,d_in_cm\n";
    *state_transfer_time_buffer << "start_timestamp,end_timestamp,duration,states_batches_count,states_sent_count\n";
    *deadband_thresholds_buffer << "timestamp,threshold,RobotID\n";
    app_start_time = steady_clock::now();

}
// Destructor
RoboticsAppStatistic::~RoboticsAppStatistic() {
    std::cout << "Destroying RoboticsAppStatistic object..." << std::endl;
    std::cout << "RoboticsAppStatistic object destroyed." << std::endl;
}

// Public methods
void RoboticsAppStatistic::addPredictionError(double prediction_error, int RobotID, double d_in_cm) {
    // Write the prediction error
    if (!prediction_buffer || prediction_buffer->str().empty()) {
        *prediction_buffer << "timestamp,prediction_error,RobotID,d_in_cm\n";
    }
    *prediction_buffer << time(nullptr) << "," << prediction_error << "," << RobotID << ","<< d_in_cm<<"\n";
}
// Public methods
void RoboticsAppStatistic::addDeadbandThreshold(double value,int RobotID) {
    // Write the prediction error
    if (!deadband_thresholds_buffer || deadband_thresholds_buffer->str().empty()) {
        *deadband_thresholds_buffer << "timestamp,threshold,RobotID\n";
    }
    *deadband_thresholds_buffer << time(nullptr) << "," << value << "," << RobotID<< "\n";
}
void RoboticsAppStatistic::addTransferTime(long start_timestamp, long end_timestamp, int states_batches_count, int states_sent_count) {
    if (!state_transfer_time_buffer || state_transfer_time_buffer->str().empty()) {
        *state_transfer_time_buffer << "start_timestamp,end_timestamp,duration,states_batches_count,states_sent_count\n";
    }
    *state_transfer_time_buffer << start_timestamp << "," << end_timestamp << ","
                                << (end_timestamp - start_timestamp) << "," << states_batches_count << ","
                                << states_sent_count << "\n";
//    std::cout << "Added value to state_transfer_time_buffer " << std::endl;
}

void RoboticsAppStatistic::incrementPacketsReceived() {
    pkt_received++;
    //This will start the timer
    if(pkt_received==1+pkt_predicted){
        app_start_time = steady_clock::now();
    }
}

void RoboticsAppStatistic::incrementPacketsSent() { pkt_sent++; }

void RoboticsAppStatistic::incrementPacketsPredicted() {
    pkt_predicted++;
}

void RoboticsAppStatistic::checkStopCondition() {
    if(is_stopping){
        return;
    }
    steady_clock::time_point current_time = steady_clock::now();
    // Calculate the elapsed time
    long elapsed_time = duration_cast<seconds>(current_time - app_start_time).count();
    if(elapsed_time>=30) {
        is_stopping=true;
        std::cout<< "[Ended] elapsed_time: "<< elapsed_time<<"s pkt_received: "<<pkt_received  <<std::endl;
        writeCSV();
    }
}


void RoboticsAppStatistic::setSentBatchesCount(int count) { sent_batches_count = count; }

void RoboticsAppStatistic::incrementSentBatchesCount(int count) { sent_batches_count += count; }

void RoboticsAppStatistic::writeCSV() {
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

    // Get current timestamp and format it
        auto now = std::chrono::system_clock::now();
        std::time_t now_c = std::chrono::system_clock::to_time_t(now);
        std::stringstream timestamp_stream;
        timestamp_stream << std::put_time(std::localtime(&now_c), "%Y%m%d_%H%M%S");
        std::string timestamp_str = timestamp_stream.str();


    // Write the transfer time
    if (state_transfer_time_buffer || !state_transfer_time_buffer->str().empty()) {
        writeToFile(dir / (timestamp_str+"_state_transfer.csv"), *state_transfer_time_buffer);
    }
    // Write the prediction error
    if (prediction_buffer || !prediction_buffer->str().empty()) {
        writeToFile(dir / (timestamp_str+"_prediction_errors.csv"), *prediction_buffer);
    }
    // Write the prediction error
    if (deadband_thresholds_buffer || !deadband_thresholds_buffer->str().empty()) {
        writeToFile(dir / (timestamp_str+"_deadband_thresholds.csv"), *deadband_thresholds_buffer);
    }
    std::unique_ptr<std::stringstream> tmp_buffer=std::make_unique<std::stringstream>();
    *tmp_buffer << "pkt_received,pkt_sent,pkt_predicted\n";
    *tmp_buffer << pkt_received << "," << pkt_sent << "," << pkt_predicted<< "\n";
    writeToFile(dir / (timestamp_str+"_pkt_statistics.csv"), *tmp_buffer);

    keepRunning = 0;

}

// Getters
int RoboticsAppStatistic::getExperimentId() const { return experiment_id; }
int RoboticsAppStatistic::getPacketsReceived() const { return pkt_received; }
int RoboticsAppStatistic::getPacketsSent() const { return pkt_sent; }
int RoboticsAppStatistic::getPacketsNotSent() const { return pkt_received-pkt_sent; }
int RoboticsAppStatistic::getPacketsPredicted() const { return pkt_predicted; }
int RoboticsAppStatistic::getSentBatchesCount() const { return sent_batches_count; }
double RoboticsAppStatistic::getSentPktsPercent() const{
    if(pkt_sent==0){
        return 0;
    }
    return getPacketsSent() * 100 / (getPacketsSent() + getPacketsNotSent() );
    // return getPacketsNotSent()/getPacketsReceived() *100;
}
std::string RoboticsAppStatistic::getPredictionBuffer() const {
    return prediction_buffer ? prediction_buffer->str() : "";
}
std::string RoboticsAppStatistic::getStateTransferBuffer() const {
    return state_transfer_time_buffer ? state_transfer_time_buffer->str() : "";
}

// Setters
void RoboticsAppStatistic::setExperimentId(int id) {

        experiment_id = id;

    }
void RoboticsAppStatistic::setPacketsReceived(int count) { pkt_received = count; }
void RoboticsAppStatistic::setPacketsPredicted(int count) { pkt_predicted = count; }
void RoboticsAppStatistic::setPredictionBuffer(const std::string &data) {
    if (prediction_buffer) {
        prediction_buffer->str(data);
        prediction_buffer->clear(); // Reset buffer state
    }
}
void RoboticsAppStatistic::setStateTransferBuffer(const std::string &data) {
    if (state_transfer_time_buffer) {
        state_transfer_time_buffer->str(data);
        state_transfer_time_buffer->clear(); // Reset buffer state
    }
}

// Private helper method
void RoboticsAppStatistic::writeToFile(const std::filesystem::path &file_path, std::stringstream &buffer) {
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
