/**
 * Muhammad Arshad
 * 26-July-2021
 * See license file
 **/
#include <chrono>
#include <thread>

#include "../../include/follower.h"
#include "../../include/follower_states.h"
extern int PROC_enabled_linear_prediction;
extern pthread_mutex_t ConnEntryLock,BucketTmpLock,DryBucketLock,BatchesLock;

extern "C" {
namespace teleop {

// std::atomic<bool> running(true)
Follower::Follower(char *server_port, char *follower_ip,
                   PacketHandlerCallback p_handler)
    : server(io_service, std::atoi(server_port)) {
  packet_handler = p_handler;
  InitializeRobot();
}
Follower::Follower(char *server_port, char *follower_ip,
                   PacketHandlerCallback p_handler,
                   PredictedPacketHandlerCallback predicted_p_handler)
    : server(io_service, std::atoi(server_port)) {
  packet_handler = p_handler;
  predicted_packet_handler = predicted_p_handler;
  InitializeRobot();
}
Follower::Follower(char *server_port, char *follower_ip)
    : server(io_service, std::atoi(server_port)) {
  packet_handler = NULL;
  InitializeRobot();
}

Follower::~Follower() {
  should_stop = true;
  if (control_thread.joinable()) {
    try {
      control_thread.join();
      std::cout << "Control thread stopped." << std::endl;
    } catch (const std::exception &e) {
      std::cerr << "Exception during thread join: " << e.what() << std::endl;
    }
  }

  std::cout << "Follower destroyed" << std::endl;
  //     // Signal thread to stop
  //            should_stop = true;

  //            // Wait for thread to finish if it's joinable
  //            if (control_thread.joinable()) {
  //                control_thread.join();
  //                std::cout<< "Thread destroyed" <<std::endl;
  //            }
  //            std::cout<< "Follower destroyed" <<std::endl;
  //     // // Ensure io_service is stopped
  //     io_service.stop();

  //     // Clean up dynamically allocated char* members
  //     // Only if these were dynamically allocated in the constructor
      // if (follower_ip!=nullptr) {
      //     delete follower_ip;
      //     follower_ip = nullptr;
      // }

  //     if (server_port !=nullptr) {
  //         delete[] server_port;
  //         server_port = nullptr;
  //     }

  //     if (server_ip!=nullptr) {
  //         delete[] server_ip;
  //         server_ip = nullptr;
  //     }
}

void Follower::InitializeRobot() {

  // server.packet_handler = packet_handler;

  // std::thread loopThread(&Follower::control_loop, this);
  // loopThread.detach();
  // std::cout << "Thread has finished." << std::endl;
  // // control_loop();

  // Set the packet handler for the server
  server.packet_handler = packet_handler;

  // Add a thread-safe flag to control the loop
  should_stop = false;

  // Create and start the control loop thread
  control_thread = std::thread([this]() {
    try {
      // Use a wrapper to handle any potential exceptions
      this->control_loop();
    } catch (const std::exception &e) {
      // Log any unexpected exceptions
      std::cerr << "Error in control loop thread: " << e.what() << std::endl;
    } catch (...) {
      // Catch any other unexpected errors
      std::cerr << "Unknown error in control loop thread" << std::endl;
    }
  });

// Optional: Set thread name for debugging
#ifdef __linux__
  pthread_setname_np(control_thread.native_handle(), "FollowerControlLoop");
#endif
}

// NOLINTNEXTLINE(performance-unnecessary-value-param)
// void read(std::function<bool(const RobotState &)> read_callback)
void Follower::control_loop() {
  auto statistics_start_time = std::chrono::steady_clock::now();

  // std::unique_lock<std::mutex> control_lock(control_mutex_,
  // std::try_to_lock); assertOwningLock(control_lock);
  time_t start_time = time(nullptr);
  std::vector<int> updated_robots_ids;

  while (!should_stop) {
    app_statistics->checkStopCondition();
    auto start = std::chrono::high_resolution_clock::now();
    pkt_counter++;
    if (server.is_state_received()) {
      std::unique_lock<std::mutex> lock(server.mtx_);
      // this code should handle reciveing multiple packets in each 1ms from the
      // Leader,
      int items_count = server._master_states.size();
      for (size_t i = 0; i < items_count; i++) {
        // pkt_recived++;
        // app_statistics->incrementPacketsReceived();
        // franka::RobotState state = server._master_states[i];
        updated_robots_ids.push_back(server._master_states[i].robotID);
        sockaddr_in client_addr;
        sockaddr_in server_addr;
        packet_handler(client_addr, server_addr,new franka::RobotState(server._master_states[i]), 500);

        // std::cout << " packet handled: " << i << std::endl;
      }
      // Remve the processed packet from the network queue
      server._master_states.erase(
          server._master_states.begin(),
          server._master_states.begin() +
              items_count); // remove the state from the network buffer
    } else {
      // std::cout << " No packets in the network queue" << std::endl;
    }

    // here we need to loop over all robots in the bucket, each FollowerState
    // that last_recived_robotstate_time <1ms we need to predict the value We
    // need to predict the value here
    // 1. read the expired  FolloweState from the bucket, expired means not
    // recived any packet from Leader for some time
    // 2. check if the state has two values
    // 3. predict the next Robot state
    // std::cout << "\n Predicting value" << std::endl;
    // make this prediction for each robot in the FollowerState bucket
    // std::this_thread::sleep_for(std::chrono::milliseconds(100)); // 1.5
    // seconds
    if(PROC_enabled_linear_prediction > 0){
      predict_missing_follower_states(updated_robots_ids);
    }

        // update statistics
        auto statistics_current_time = std::chrono::steady_clock::now();
        std::chrono::duration<double> statistics_elapsed_seconds =statistics_current_time - statistics_start_time;

        if (statistics_elapsed_seconds.count() >= 1.0) {

        std::cout << "[States Statistics] count:"
                    << follower_get_number_of_states() << std::endl;
        std::cout << "[Packets Statistics] Total pkts at Follower: "
                    << app_statistics->getPacketsReceived() + app_statistics->getPacketsPredicted()
                    << " , recived from Leader: " << app_statistics->getPacketsReceived()
                    << " , Pkt predicted: " <<  app_statistics->getPacketsPredicted() << " => Recieve %"
                    << "\n"
                    << std::endl;
        statistics_start_time = statistics_current_time;
        }

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsed = end - start;
    if (elapsed.count() > 1.0) {
    }
    // Calculate sleep duration to ensure 1ms loop interval
    std::chrono::duration<double, std::milli> sleep_duration(3.0 - elapsed.count());
    if (sleep_duration.count() > 0) {
        // std::cout<< "slepp for: " << sleep_duration.count() <<std::endl;

      std::this_thread::sleep_for(sleep_duration);
    }
    updated_robots_ids.clear();
  } // end of while
  std::cout << "Thread stopped" << std::endl;
}
// void Follower::GoHome()
// {
//     std::array<double, 7> q_goal = {{0, -M_PI_4, 0, -3 * M_PI_4, 0, M_PI_2,
//     M_PI_4}}; MotionGenerator motion_generator(0.5, q_goal);
//     robot.control(motion_generator);
// }

// void Follower::Control( std::function<franka::Torques(
//     const franka::RobotState& _fstate,  const franka::RobotState& _lstate,
//     franka::Duration period,  bool _is_leader_state_received )> control_loop)
// {

//     robot.control(
//         [this, &control_loop]( const franka::RobotState& robot_state,
//         franka::Duration period )
//         -> franka::Torques
//         {
//             // send state the other end
//             server.DoSend(robot_state);
//             _slave_state = robot_state;
//             _master_state = server._master_state;
//             is_state_received = server.is_state_received;

//             // call user callback
//             franka::Torques _torques = control_loop(_slave_state,
//             _master_state, period, is_state_received);

//             franka::Torques zero_torques{{0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
//             0.0}}; return _torques;
//         }
//     );

// }

void Follower::Read(franka::RobotState &robot_state) {
  // std::cout << "\n ** Follower::Read()" << std::endl;
  // // send state the other end
  // server.DoSend(robot_state);
  // _slave_state = robot_state;
  // _master_state = server._master_state;

  // is_state_received = server.is_state_received;
  // // call user callback
  // // bool read_state = read_loop(_slave_state, _master_state, _duration,
  // is_state_received);
}
} // namespace teleop
}
