#include <iostream>
#include <iomanip>
#include <array>
#include <cstring>
#include <arpa/inet.h>
#include <sys/socket.h>
#include "../include/robot_state.h"
// #include "server.h"

#include <SDMBN.h>
#include "../include/SDMBNLocal.h"
#include "../include/leader_states.h"
#include "../include/leader.h"
#include "../include/RoboticsAppStatistic.h"
#include "../include/commons.h"

extern int PROC_enabled_deadbands;
extern int PROC_IS_DB_adaptive;
int DB_threshold_type=0; //0:position filed, 1: all fields


volatile sig_atomic_t keepRunning = 1;
int sockfd = socket(AF_INET, SOCK_DGRAM, 0);

// state number for second client
extern int sdmbn_conn_second_state;
// state number for listen thread
extern int sdmbn_conn_listen_state;

// Signal handler for SIGINT
void handleSignal(int signal) {
    if (signal == SIGINT || signal == SIGTERM || signal == SIGQUIT || signal == SIGKILL) {
        std::cout << "\nCaught signal SIGINT (Ctrl+C). Preparing to exit...\n";
        keepRunning = 0; // Set the flag to exit the main loop
        close(sockfd);
    }
}

void deserializeRobotState(const char* data, franka::RobotState& robot_state) {
    std::memcpy(&robot_state, data, sizeof(franka::RobotState));
}
	auto statistics=std::make_unique<RoboticsAppStatistic>(std::string("leader"));

void timer() {
    int count=0;
    while (keepRunning) {
        count++;
        auto now = std::chrono::system_clock::now();
        std::time_t current_time = std::chrono::system_clock::to_time_t(now);
        statistics->checkStopCondition();
         std::cout  << "[States Statistics] count:" << leader_get_number_of_states() << std::endl;
        std::cout   << "[Packets Statistics] received by leader:" << statistics->getPacketsReceived()
                    << " ,sent to follower:" << statistics->getPacketsSent()
                    << " ,Not sent:" << statistics->getPacketsNotSent() << " => Sent %"
                    <<  statistics->getSentPktsPercent() << " ,enabled_deadbands:"
                    << PROC_enabled_deadbands << ", PROC_DB_threshold=" << PROC_DB_threshold << "\n"
                    << std::endl;

        // Sleep for 1 second
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    std::cout << "End of timer " <<std::endl;
    close(sdmbn_conn_second_state);
    close(sdmbn_conn_listen_state);
    close(sockfd);
}

//int not_sent = 0;
//int sent = 0;
double DB_threshold_increament_step=0.00003;
double DB_threshold_decreament_step=0.0001;
int DB_threshold_update_method=0; //0: prediction error, 1: _pred > d_real, 2: d_pred > DB_threshold_update_threshold
double DB_threshold_update_threshold=0.1;
double DB_threshold_min=0.00001;
double DB_threshold_max=0.0009;
int main(int argc, char *argv[])
{

    if (argc < 3)
    {
        std::cerr << "Usage: " << argv[0] << "  <server-port>  <server-pc-host> [<exp_id> <PROC_enabled_deadbands> <PROC_DB_threshold> <PROC_IS_DB_adaptive> <DB_threshold_increament_step_size> <DB_threshold_decreament_step>] \n";
        return 1;
    }

        // Register the signal handler
    std::signal(SIGINT, handleSignal);

    auto start_time = std::chrono::steady_clock::now();
    teleop::Leader leader(argv[1], argv[2], argv[2]);

    const char *server_ip = "0.0.0.0";
    const int server_port = 5005;

    int exp_id=0;
    if(argc>3){
        exp_id=atoi(argv[3]);;
    }
    statistics->setExperimentId(exp_id);
    std::cout << "ExpirementID: " << exp_id <<std::endl;

    if(argc>4){
        PROC_enabled_deadbands=atoi(argv[4]);
        std::cout << "PROC_enabled_deadbands: " << PROC_enabled_deadbands <<std::endl;

    }
    if(argc>5){
        PROC_DB_threshold=atof(argv[5]);
        std::cout << "PROC_DB_threshold: " << PROC_DB_threshold <<std::endl;
    }

    if(argc>6){
        PROC_IS_DB_adaptive=atoi(argv[6]);
        std::cout << "PROC_IS_DB_adaptive: " << PROC_IS_DB_adaptive <<std::endl;
    }

    if(argc>7){
        DB_threshold_increament_step=atof(argv[7]);
        std::cout << "DB_threshold_increament_step: " << DB_threshold_increament_step <<std::endl;
    }
    if(argc>8){
        DB_threshold_decreament_step=atof(argv[8]);
        std::cout << "DB_threshold_decreament_step: " << DB_threshold_decreament_step <<std::endl;
    }
    if(argc>9){
        DB_threshold_type=atof(argv[9]);
        std::cout << "DB_threshold_type: " << DB_threshold_type <<std::endl;
    }
    if(argc>10){
        DB_threshold_update_method=atof(argv[10]);
        std::cout << "DB_threshold_update_method: " << DB_threshold_update_method <<std::endl;
    }
    if(argc>11){
        DB_threshold_update_threshold=atof(argv[11]);
        std::cout << "DB_threshold_update_threshold: " << DB_threshold_update_threshold <<std::endl;
    }
    if(argc>12){
        DB_threshold_min=atof(argv[12]);
        std::cout << "DB_threshold_min: " << DB_threshold_min <<std::endl;
    }
    if(argc>13){
        DB_threshold_max=atof(argv[13]);
        std::cout << "DB_threshold_max: " << DB_threshold_max <<std::endl;
    }
    std::cout << "Initialize SDMBN " <<std::endl;

    // Initialize SDMBN
    SDMBNLocals locals;
    bzero(&locals, sizeof(locals));
    locals.put_perflow = &leader_local_put_perflow;
    locals.delete_all_flows = &leader_local_del_multiflow;
    locals.delete_multiflow = &leader_local_del_multiflow;
    locals.delete_perflow = &leader_local_del_perflow;

    // PROC:
    locals.local_get_perflow_keys_info = &leader_local_get_perflow_keys_info;
    locals.local_prepare_flows_for_transfer = &leader_local_prepare_flows_for_transfer;
    locals.send_prepared_states = &local_send_prepared_states;
    locals.track_prepared_states = &local_track_prepared_states;

    sdmbn_init(&locals);

    if (sockfd < 0)
    {
        std::cerr << "Failed to create socket" << std::endl;
        return 1;
    }

    sockaddr_in server_addr;
    std::memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr(server_ip);
    server_addr.sin_port = htons(server_port);

    if (bind(sockfd, (sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        std::cerr << "Failed to bind socket" << std::endl;
        // close(sockfd);
        return 1;
    }

    std::cout << "Server listening on " << server_ip << ":" << server_port << "..." << std::endl;
    std::thread timer_thread(timer);

    franka::RobotState *last_sent_robot_state;
    franka::RobotState *last_sent_robot_state0;
    franka::RobotState *last_sent_robot_state1;
    franka::RobotState *last_sent_robot_state2;

    // Set socket timeout
    struct timeval tv;
    tv.tv_sec = 5;  // 5 seconds timeout
    tv.tv_usec = 0;
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof(tv));


    while (keepRunning)
    {
        franka::RobotState robot_state;
        char buffer[65536];
        sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        ssize_t received_bytes = recvfrom(sockfd, buffer, sizeof(buffer), 0, (sockaddr *)&client_addr, &client_len);
        if (received_bytes > 0)
        {
            buffer[received_bytes] = '\0';
            // update_from_json_data(buffer, robot_state);
            deserializeRobotState(buffer, robot_state);
            // deserializeCBOR(buffer, received_bytes, robot_state);
            if(statistics->getPacketsReceived()==1){
                std::cout<<"\n"<< robot_state <<std::endl;
            }
            statistics->incrementPacketsReceived();

            last_sent_robot_state = get_Robotstate_by_RobotID(robot_state.robotID);
            if (PROC_enabled_deadbands > 0)
            {
                double db_th=get_DB_threshold_by_RobotID(robot_state.robotID);
                statistics->addDeadbandThreshold(db_th,robot_state.robotID);
                bool is_passed_threshold = true;
                if (last_sent_robot_state != nullptr)
                {
                    auto distance=measureDistanceBetweenTwoRobotState(last_sent_robot_state, &robot_state);
                    is_passed_threshold = distance > db_th;
                    std::cout <<  "distance: "<< distance << " , db_th:" << db_th<< " ,is_passed_threshold:"<<is_passed_threshold <<std::endl;
                    // is_passed_threshold = isDifferenceAboveThreshold(last_sent_robot_state, robot_state, db_th);
                }

                if (is_passed_threshold)
                {
                    leader.Read(robot_state);
                    statistics->incrementPacketsSent();
                    //update the state to store the last recived message from the robot and also the last message sent to the follower
                    leader_add_or_update_client_state(client_addr, server_addr, (new franka::RobotState(robot_state)), received_bytes);

                }else{
                    //just store the last message from the robot
                    leader_update_robot_lastRecivedState((new franka::RobotState(robot_state)));
                }

            }
            else
            {
                leader.Read(robot_state);
                leader_add_or_update_client_state(client_addr, server_addr, (new franka::RobotState(robot_state)), received_bytes);
                statistics->incrementPacketsSent();
            }
//            if(statistics->getPacketsReceived()==5000){
//                statistics->writeCSV();
//            }


        }
    }
    std::cout << "END" << std::endl;
      // Wait for the timer thread to finish
    timer_thread.join();
    close(sdmbn_conn_second_state);
    close(sdmbn_conn_listen_state);
    close(sockfd);

    return 0;
}
