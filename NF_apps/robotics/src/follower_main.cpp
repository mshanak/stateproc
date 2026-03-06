#include <iostream>
#include <iomanip>
#include <array>
#include <cstring>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "../include/robot_state.h"
// #include "server.h"
#include "../include/commons.h"

#include <SDMBN.h>
#include "../include/SDMBNLocal.h"
#include "../include/follower_states.h"
#include "../include/follower.h"
#include "../include/cli_helpers.h"

extern int PROC_enabled_linear_prediction;
extern int PROC_send_feedback;
int PROC_linear_prediction_feedback_ratio;

extern int MAX_PROC_linear_prediction_feedback_ratio;
extern int MIN_PROC_linear_prediction_feedback_ratio;
extern int THRESHOLD_PROC_linear_prediction_feedback_ratio_INCREMENT;

// Flag to indicate if the program should exit
volatile sig_atomic_t keepRunning = 1;

// Signal handler for SIGINT
void handleSignal(int signal) {
    if (signal == SIGINT) {
        std::cout << "\nCaught signal SIGINT (Ctrl+C). Preparing to exit...\n";
        keepRunning = 0; // Set the flag to exit the main loop
    }
}




int main(int argc, char *argv[])
{




    if (argc < 3)
    {
        std::cerr   << "Usage: " << argv[0]
                    << " <server-port> <expirement_id>"
                    << " [<PROC_enabled_linear_prediction> <PROC_send_feedback> <MPROC_linear_prediction_feedback_ratio>"
                    << "<THRESHOLD_PROC_linear_prediction_feedback_ratio_INCREMENT> <MAX_PROC_linear_prediction_feedback_ratio>"
                    <<" <MIN_PROC_linear_prediction_feedback_ratio>] \n";
        return 1;
    }


    std::string follower_port,follower_ip;
    parseArgument(argc, argv, "--follower-ip", follower_ip, std::string("0.0.0.0"));
    parseArgument(argc, argv, "--follower-port", follower_port, std::string("8889"));


    // Parse and assign values using parseArgument
    int exp_id=0;
    parseArgument(argc, argv, "--expirement_id", exp_id, 0);
    parseArgument(argc, argv, "--enable-linear-prediction", PROC_enabled_linear_prediction, PROC_enabled_linear_prediction);
    // parseArgument(argc, argv, "--enable-linear-prediction", PROC_enabled_linear_prediction, PROC_enabled_linear_prediction);
    parseArgument(argc, argv,  "--send-feedback", PROC_send_feedback, PROC_send_feedback);
    parseArgument(argc, argv, "--linear-prediction-ratio", PROC_linear_prediction_feedback_ratio, PROC_linear_prediction_feedback_ratio);
    parseArgument(argc, argv, "--threshold-increment", THRESHOLD_PROC_linear_prediction_feedback_ratio_INCREMENT, THRESHOLD_PROC_linear_prediction_feedback_ratio_INCREMENT);
    parseArgument(argc, argv, "--max-linear-prediction-ratio", MAX_PROC_linear_prediction_feedback_ratio, MAX_PROC_linear_prediction_feedback_ratio);
    parseArgument(argc, argv, "--min-linear-prediction-ratio", MIN_PROC_linear_prediction_feedback_ratio, MIN_PROC_linear_prediction_feedback_ratio);

    // Output the values to verify parsing
    std::cout << "follower_ip: " << follower_ip << std::endl;
    std::cout << "server_port: " << follower_port << std::endl;
    std::cout << "expirement_id: " << exp_id << std::endl;
    std::cout << "PROC_enabled_linear_prediction: " << PROC_enabled_linear_prediction << std::endl;
    std::cout << "PROC_send_feedback: " << PROC_send_feedback << std::endl;
    std::cout << "PROC_linear_prediction_feedback_ratio: " << PROC_linear_prediction_feedback_ratio << std::endl;
    std::cout << "THRESHOLD_PROC_linear_prediction_feedback_ratio_INCREMENT: " << THRESHOLD_PROC_linear_prediction_feedback_ratio_INCREMENT << std::endl;
    std::cout << "MAX_PROC_linear_prediction_feedback_ratio: " << MAX_PROC_linear_prediction_feedback_ratio << std::endl;
    std::cout << "MIN_PROC_linear_prediction_feedback_ratio: " << MIN_PROC_linear_prediction_feedback_ratio << std::endl;


    setExpirementID(exp_id);

    // Register the signal handler
    std::signal(SIGINT, handleSignal);

    char* follower_ip_chr = new char[follower_ip.length() + 1];
    char* follower_port_chr = new char[follower_port.length() + 1];
    std::strcpy(follower_ip_chr, follower_ip.c_str());
    std::strcpy(follower_port_chr, follower_port.c_str());
    teleop::Follower follower(follower_port_chr, follower_ip_chr,
                              (PacketHandlerCallback)follower_add_or_update_client_state,
                              (PredictedPacketHandlerCallback)follower_update_state_by_prediction);
    // teleop::Follower follower(argv[1],argv[1]);
    // follower.packet_handler=&follower_add_or_update_client_state;
    std::cout << "started 00" << std::endl;

    // Initialize SDMBN
    SDMBNLocals locals;
    bzero(&locals, sizeof(locals));
    // locals.get_perflow = &follower_local_get_perflow;
    locals.put_perflow = &follower_local_put_perflow;
    // locals.get_multiflow = &local_get_multiflow;
    // locals.put_multiflow = &local_put_multiflow;
    locals.delete_all_flows = &follower_local_del_multiflow;
    locals.delete_multiflow = &follower_local_del_multiflow;
    locals.delete_perflow = &follower_local_del_perflow;
    // locals.process_packet = &local_process_packet;
    // locals.device = config.dev;
    // PROC:
    locals.local_get_perflow_keys_info = &follower_local_get_perflow_keys_info;
    locals.local_prepare_flows_for_transfer = &follower_local_prepare_flows_for_transfer;
    locals.send_prepared_states = &follower_local_send_prepared_states;
    locals.track_prepared_states = &local_track_prepared_states;
    locals.handle_batch_Ack=&local_handle_batch_Ack;

    sdmbn_init(&locals);
    // Main loop
    while (keepRunning) {
        // Simulate work
        std::cout << ".";
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    std::cout << "EDN 00" << std::endl;

    return 0;
}
