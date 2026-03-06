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
using namespace std::chrono;
//#define MAX_PKT_STOP 15000  // this variable is used to stop the program and save the statistics as CSV file

class CarsAppStatistic {
public:
    // Constructor
    CarsAppStatistic();
    // CarsAppStatistic(std::string sub_folder);
    CarsAppStatistic(std::string sub_folder,int duration);

    // Destructor
    ~CarsAppStatistic();

    // Public methods
    // void addTransferTime(long start_timestamp, long end_timestamp, int states_batches_count, int states_sent_count);
    void addTransferTime(long state_prepare_started_at, long state_prepare_finished_at,long state_transfer_started_at,long state_transfer_endeded_at ,int states_batches_count, int states_sent_count);
    void addPktTimeStamp(long start_timestamp, long end_timestamp);
    void writeCSV();
    void checkStopCondition();

    // Getters
    int getExperimentId() const;
    std::string getStateTransferBuffer() const;
    std::string getPktsTimestampsBuffer() const;

    // Setters
    void setExperimentId(int id);
    void setExperimentDuration(int duration);
    void setPredictionBuffer(const std::string &data);
    void setStateTransferBuffer(const std::string &data);

private:
    // Private member variables
    std::string sub_folder;
    int experiment_id = 0;
    int sent_batches_count = 0;
    int max_pkt_befor_stop=100;
    int exp_duration=30; //seconds: the exp will stop after this duration
    std::unique_ptr<std::stringstream> pkts_timestamps_buffer;
    std::unique_ptr<std::stringstream> state_transfer_time_buffer;
    steady_clock::time_point app_start_time;
    bool is_stopping=false;
    // Helper method to write data to a file
    void writeToFile(const std::filesystem::path &file_path, std::stringstream &buffer);
};

#endif // ROBOTICS_APP_STATISTIC_H
