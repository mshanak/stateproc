/**
 * Muhammad Arshad
 * 26-July-2021
 * See license file
 **/

#include "../../include/network_server.h"

namespace teleop
{

    NetworkServer::NetworkServer(boost::asio::io_service &io_service, short port)
        : socket_(io_service, udp::endpoint(udp::v4(), port))
    {

        DoReceive();
        // multiple threads
        for (unsigned i = 0; i < boost::thread::hardware_concurrency() * 2; ++i)
        {
            tg.create_thread(boost::bind(&boost::asio::io_service::run, &io_service));
        }
    }
    std::atomic<bool> should_stop{false};
    // NetworkServer::~NetworkServer()
    // {
    //     tg.join_all();
    // }
    bool NetworkServer::is_state_received()
    {
        std::unique_lock<std::mutex> lock(mtx_);
        // std::cout << "queu count= " << _master_states.size() << std::endl;
        if (_master_states.size() > 0)
        {
            return true;
        }
        else
        {
            return false;
        }
    }

    void NetworkServer::DoSend(const franka::RobotState &robot_state)
    {
        teleop::message<CustomType> msg;
        msg.header.id = CustomType::RobotStateFull;
        msg << robot_state;

        socket_.async_send_to(boost::asio::buffer(msg.body.data(), msg.body.size()), slave_endpoint,
                              [this](boost::system::error_code ec, std::size_t bytes_sent)
                              {
                                  if (!ec && bytes_sent == received_bytes)
                                  {
                                      if (debug)
                                          std::cout << "[Server][Sent][Bytes][" << slave_endpoint << "]" << bytes_sent << std::endl;
                                  }
                              });
    }

    void NetworkServer::DoReceive()
    {
        if (should_stop) {
            std::cout << "Stopping DoReceive due to shutdown signal." << std::endl;
            return; // Exit immediately if stopping
        }
        msgIn.body.clear();
        msgIn.header.size = msgIn.size();
        msgIn.body.resize(received_bytes);

        socket_.async_receive_from(
            boost::asio::buffer(msgIn.body.data(), msgIn.body.size()), slave_endpoint,
            [this](boost::system::error_code ec, std::size_t bytes_recvd)
            {
                if (!ec && bytes_recvd > 0)
                {    std::unique_lock<std::mutex> lock(mtx_);
                    // master state received here (from master)
                    franka::RobotState _master_state;
                    msgIn.body.resize(bytes_recvd);
                    msgIn >> _master_state;
                    _master_states.push_back(_master_state);
                   
                }
                DoReceive();
            });
    }
    NetworkServer::~NetworkServer() {
            std::cout << "Destroying NetworkServer..." << std::endl;

            try {
                should_stop = true; // Signal threads to stop
                // Close the socket if it's open
                if (socket_.is_open()) {
                    socket_.close();
                    std::cout << "Socket closed." << std::endl;
                }
                // Stop any threads in the thread group
                tg.join_all();
                std::cout << "All threads in the thread group stopped." << std::endl;

                // Clear the master states vector
                std::unique_lock<std::mutex> lock(mtx_);
                _master_states.clear();
                std::cout << "Cleared master states." << std::endl;

            } catch (const std::exception& e) {
                std::cerr << "Exception in NetworkServer destructor: " << e.what() << std::endl;
            } catch (...) {
                std::cerr << "Unknown exception in NetworkServer destructor." << std::endl;
            }

            std::cout << "NetworkServer destroyed." << std::endl;
        }
}
