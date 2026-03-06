 
#pragma once

#include "commons.h"
#include "messages.h"
#include "../include/robot_state.h"
#include <iostream>

namespace teleop
{
    class NetworkServer {
        public:
            NetworkServer(boost::asio::io_service& io_service, short port);
            ~NetworkServer();
    
            // franka::RobotState _master_state;
            std::vector<franka::RobotState> _master_states={};

            // franka::RobotState _slave_state;
            bool is_state_received();
            mutable std::mutex mtx_;

            void DoSend(const franka::RobotState& robot_state);
            PacketHandlerCallback packet_handler;
            udp::endpoint slave_endpoint;


        private: 

            void DoReceive();
            bool debug = false;

            teleop::message<CustomType> msgIn;

            // networking stuff
            boost::thread_group tg;
            udp::socket socket_;
            std::size_t received_bytes = 4096;
    };
}
