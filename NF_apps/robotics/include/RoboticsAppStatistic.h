#ifndef ROBOTICS_APP_STATISTIC_H
#define ROBOTICS_APP_STATISTIC_H

#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <unordered_map>
//#define MAX_PKT_STOP 15000  // this variable is used to stop the program and save the statistics as CSV file
using namespace std::chrono;

class RoboticsAppStatistic {
public:
    // Constructor
    RoboticsAppStatistic();
    RoboticsAppStatistic(std::string sub_folder);

    // Destructor
    ~RoboticsAppStatistic();

    // Public methods
    void addDeadbandThreshold(double value,int RobotID);
    void addPredictionError(double prediction_error,int RobotID, double d_in_cm);
    void addTransferTime(long start_timestamp, long end_timestamp, int states_batches_count, int states_sent_count);
    void incrementPacketsReceived();
    void incrementPacketsSent();
    void incrementPacketsPredicted();
    void setSentBatchesCount(int count);
    void incrementSentBatchesCount(int count);
    void writeCSV();
    void checkStopCondition();

    // Getters
    int getExperimentId() const;
    int getPacketsReceived() const;
    int getPacketsPredicted() const;
    int getPacketsSent() const;
    int getPacketsNotSent() const;
    int getSentBatchesCount() const;
    double getSentPktsPercent() const;
    std::string getPredictionBuffer() const;
    std::string getStateTransferBuffer() const;
    // Setters
    void setExperimentId(int id);
    void setPacketsReceived(int count);
    void setPacketsPredicted(int count);
    void setPredictionBuffer(const std::string &data);
    void setStateTransferBuffer(const std::string &data);

private:
    // Private member variables
    std::string sub_folder;
    int experiment_id = 0;
    int pkt_sent = 0;
    int pkt_received = 0;
    int pkt_predicted = 0;
    int sent_batches_count = 0;
    int max_pkt_befor_stop=100;
    std::unique_ptr<std::stringstream> prediction_buffer;
    std::unique_ptr<std::stringstream> state_transfer_time_buffer;
    std::unique_ptr<std::stringstream> deadband_thresholds_buffer;
    // std::unordered_map<int, int> exp_id_to_robot_count = {
    //     {1, 15000}, {2, 30000}, {3, 30000}, {4, 30000},
    //     {5, 1}, {6, 10}, {7, 100}, {8, 500},
    //     {9, 1}, {10, 10}, {11, 100}, {12, 500},
    //     {13, 1}, {14, 10}, {15, 100}, {16, 500}
    // };
    steady_clock::time_point app_start_time;
    bool is_stopping=false;
    // Helper method to write data to a file
    void writeToFile(const std::filesystem::path &file_path, std::stringstream &buffer);
};

#endif // ROBOTICS_APP_STATISTIC_H
