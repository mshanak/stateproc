/**
 * UDP Server -> Slave Robot
 * UDP Client -> Master Robot
 *
 *
 * Muhammad Arshad
 * 07-July-2021
 **/

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdlib.h>

// #include <Eigen/Dense>
// #include <eigen3/Eigen/Dense>

// #include <franka/exception.h>
// #include <franka/robot.h>
// #include <franka/duration.h>
// #include <franka/model.h>
// #include "examples_common.h"

#include "../include/messages.h"
#include "../include/commons.h"
#include "../robot_state.h"

#include <boost/asio.hpp>
#include <boost/thread.hpp>

using boost::asio::ip::udp;

enum
{
    max_length = 8192
};

class server
{
public:
    server(boost::asio::io_service &io_service, short port, char *slave_ip)
        : socket_(io_service, udp::endpoint(udp::v4(), port))
    {
        memset(receive_data_, 0, sizeof(receive_data_));
        std::cout << "This is a UDP server" << std::endl;
        do_receive();

        // single thread
        // boost::thread(boost::bind(&boost::asio::io_service::run, &io_service));

        // multiple threads
        for (unsigned i = 0; i < boost::thread::hardware_concurrency(); ++i)
            tg.create_thread(boost::bind(&boost::asio::io_service::run, &io_service));

        // if running without an actual robot
        // test_loop();

        // if running with a robt
        // initialize_robot(slave_ip);
    }

    ~server()
    {
        tg.join_all();
    }

    void test_loop()
    {
        while (true)
        {
            // franka::RobotState fake_state;

            // fake_state.q = {fake_joint_values, fake_joint_values, fake_joint_values, fake_joint_values, fake_joint_values, fake_joint_values, fake_joint_values};
            // fake_joint_values += 0.1;
            // if (fake_joint_values > 1) fake_joint_values = 0.1;

            // _slave_state = fake_state;

            // std::cout << "Joints: " ;
            // for ( int i = 0; i < _slave_state.q.size(); i++)
            // {
            //     std::cout << _master_state.q.at(i) - _slave_state.q.at(i) << "  " ;
            // }
            // std::cout << std::endl;

            // do_send( fake_state );

            // boost::this_thread::sleep( boost::posix_time::milliseconds(10) );
        }
    }

    // bool initialize_robot(char* slave_ip)
    // {
    //     try
    //     {
    //         franka::Robot robot(slave_ip);
    //         // setup_state_read_loop(robot);
    //         setDefaultBehavior(robot);
    //         setup_initial_pose(robot);
    //         setup_position_control(robot);
    //     }
    //     catch (franka::Exception const& e)
    //     {
    //         std::cout << e.what() << std::endl;
    //         return false;
    //     }
    // }

    // void setup_state_read_loop(franka::Robot& robot)
    void setup_state_read_loop()
    {
        // robot.read(  [this] (const franka::RobotState& robot_state)
        // {
        //     _slave_state = robot_state;
        //     do_send(_slave_state);

        //     if (is_master_state_received)
        //     {
        //         double Kp = 0.1;
        //         std::array<double, 7> desired ;
        //         for ( int i = 0; i < _master_state.q.size(); i++)
        //         {
        //             desired[i] = Kp * ( _master_state.q[i] - _slave_state.q[i] ) ;
        //         }

        //         print_array(desired, "After Kp: " );
        //     }

        //     return true;
        // });
    }

    void do_receive()
    {
        msgIn.body.clear();
        msgIn.header.size = msgIn.size();
        msgIn.body.resize(received_bytes);

        std::cout << "\nListening for messages\n"
                  << std::endl;

        socket_.async_receive_from(
            boost::asio::buffer(msgIn.body.data(), msgIn.body.size()), slave_endpoint,
            [this](boost::system::error_code ec, std::size_t bytes_recvd)
            {
                if (!ec && bytes_recvd > 0)
                {
                    // master state received here (from master)
                    msgIn.body.resize(bytes_recvd);
                    msgIn >> _master_state;
                    is_master_state_received = true;
                    std::cout << "[Slave][Received][Bytes][" << slave_endpoint << "]\t" << bytes_recvd << std::endl;
                    print_array(_master_state.q, "Position");
                    // print_array( _master_state.dq , "Speeds");
                    // print_array( _master_state.tau_J , "Torques");
                }
                do_receive();
            });
    }

    void do_send(const franka::RobotState &robot_state)
    {
        teleop::message<CustomType> msg;
        msg.header.id = CustomType::RobotStateFull;
        msg << robot_state;

        socket_.async_send_to(boost::asio::buffer(msg.body.data(), msg.body.size()), slave_endpoint,
                              [this](boost::system::error_code ec, std::size_t bytes_sent)
                              {
                                  if (!ec && bytes_sent == received_bytes)
                                  {
                                      // slave state message sent here (to master)
                                      if (debug)
                                          std::cout << "[Slave][Sent][Bytes][" << slave_endpoint << "]" << bytes_sent << std::endl;
                                  }
                              });
    }

    void print_array(std::array<double, 7> &arr, std::string name)
    {
        // std::string name = "Joints: ";
        std::cout << name.c_str();
        for (int i = 0; i < arr.size(); i++)
        {
            std::cout << "  " << arr[i] << " , ";
        }
        std::cout << std::endl;
    }

    void print_array(std::vector<std::uint8_t> &arr)
    {
        std::string name = "Raw";
        std::cout << name.c_str() << ":  ";
        for (int i = 0; i < arr.size(); i++)
        {
            std::cout << (int)arr[i] << " , ";
        }
        std::cout << std::endl;
    }

private:
    // networking stuff
    boost::thread_group tg;
    udp::socket socket_;
    udp::endpoint slave_endpoint;
    int max_length = 8192;
    char send_data_[8192];
    char receive_data_[8192];
    franka::RobotState _master_state;
    franka::RobotState _slave_state;

    double fake_joint_values = 0.1;
    bool is_master_state_received = false;

    std::size_t received_bytes = 4096;
    teleop::message<CustomType> msgIn;
    teleop::message<CustomType> msgOut;

    bool debug = false;

}; // end of client

int main(int argc, char *argv[])
{
    if (argc != 3)
    {
        std::cerr << "Usage: " << argv[0] << "  <server-port>  <slave-robot-hostname> \n";
        return 1;
    }

    short port = std::atoi(argv[1]);
    boost::asio::io_service io_service;
    server s(io_service, port, argv[2]);
    std::cout << "bye bye server! " << std::endl;
    return 0;
}