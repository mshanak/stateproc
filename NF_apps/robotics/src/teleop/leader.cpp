
#include "../../include/leader.h"

namespace teleop
{

    Leader::Leader(char *server_port, char *server_ip, char *leader_ip)
        : client(io_service, server_port, server_ip)
    {
        InitializeRobot();
    }

    Leader::~Leader()
    {
        should_stop = true;
        std::cout << "Leader::~Leader()" << std::endl;
    }

    void Leader::InitializeRobot()
    {

        // try
        // {
        //     setDefaultBehavior(robot);
        //     // Set additional parameters always before the control loop, NEVER in the control loop!
        //     // Set collision behavior.
        //     robot.setCollisionBehavior(
        //         {{20.0, 20.0, 18.0, 18.0, 16.0, 14.0, 12.0}}, {{20.0, 20.0, 18.0, 18.0, 16.0, 14.0, 12.0}},
        //         {{20.0, 20.0, 18.0, 18.0, 16.0, 14.0, 12.0}}, {{20.0, 20.0, 18.0, 18.0, 16.0, 14.0, 12.0}},
        //         {{20.0, 20.0, 20.0, 25.0, 25.0, 25.0}}, {{20.0, 20.0, 20.0, 25.0, 25.0, 25.0}},
        //         {{20.0, 20.0, 20.0, 25.0, 25.0, 25.0}}, {{20.0, 20.0, 20.0, 25.0, 25.0, 25.0}});
        // }
        // catch (franka::Exception const &e)
        // {
        //     std::cout << e.what() << std::endl;
        // }
    }

    void Leader::Read(franka::RobotState &robot_state)
    {
        // send state the other end
        client.DoSend(robot_state);
        _master_state = robot_state;
        _slave_state = client._slave_state;
        is_state_received = client.is_state_received;
    }

}