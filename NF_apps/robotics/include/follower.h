#ifndef FOLLOWER_H
#define FOLLOWER_H

#pragma once

#include "commons.h"
#include "messages.h"
#include "../include/network_server.h"
// #include "examples_common.h"
#include "../include/robot_state.h"
namespace teleop
{
    class Follower {
        public:
            Follower(char* server_port, char* follower_ip);
            Follower(char* server_port, char* follower_ip, PacketHandlerCallback p_handler);
            Follower(char* server_port, char* follower_ip, PacketHandlerCallback p_handler,PredictedPacketHandlerCallback predicted_p_handler);


            franka::RobotState _master_state;
            franka::RobotState _slave_state;
            bool is_state_received ;
            int pkt_counter=0;
            int pkt_recived=0;
            int pkt_predicted=0;
            std::atomic<bool> should_stop{false};
            std::thread control_thread;
            // void GoHome();

            // void Control(  std::function<franka::Torques(
            //             const franka::RobotState& _fstate,  const franka::RobotState& _lstate,
            //             franka::Duration period,  bool _is_leader_state_received )> control_loop
            //         );

            // void Read( std::function<bool(
            //             const franka::RobotState& _fstate,  const franka::RobotState& _lstate,
            //             franka::Duration period,  bool _is_leader_state_received )> read_loop
            //         );

            void Read(franka::RobotState& _fstate);
            void control_loop();

            PacketHandlerCallback packet_handler;
            PredictedPacketHandlerCallback predicted_packet_handler;
            ~Follower();

        private:
            char* follower_ip;
            char* server_port;
            char* server_ip;
            boost::asio::io_service io_service;
            teleop::NetworkServer server;

            // franka::Robot robot;
            void InitializeRobot();

    };
}

#endif