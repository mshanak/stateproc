#ifndef COMMONS_H
#define COMMONS_H
#pragma once

#include <memory>
#include <thread>
#include <mutex>
#include <deque>
#include <vector>
#include <iostream>
#include <algorithm>
#include <chrono>
#include <cstdint>

#include <boost/bind/bind.hpp>
#include <boost/thread.hpp>
#include <boost/asio.hpp>
#include <boost/asio/buffer.hpp>
#include "robot_state.h"

// #include <franka/robot.h>
// #include <franka/robot_state.h>
// #include <franka/errors.h>
// #include <franka/duration.h>
// #include <franka/exception.h>

#define MAX_BATCH_SIZE 65507  // 64KB - tcp packet size, this variable is used for batching the state transfer

using boost::asio::ip::udp;


enum class CustomType : uint32_t
{
    RobotStateFull,
    RobotPositionOnly,
    RobotSpeedOnly,
    RobotTorqueOnly,
};
typedef std::function<void(int,  franka::RobotState *)> PredictedPacketHandlerCallback;
typedef std::function<void(sockaddr_in, sockaddr_in, franka::RobotState *, ssize_t)> PacketHandlerCallback;

/**
The function calculates the Euclidean distance between two instances of RobotState.
The Euclidean distance is computed by taking the square root of the sum of the squared differences between corresponding components of the two states.
Specifically, it calculates the distance for three attributes: O_T_EE, O_dP_EE_d, and K_F_ext_hat_K, which represent arrays of different lengths.
 */
extern double measureDistanceBetweenTwoRobotState(franka::RobotState *predicted_state, franka::RobotState *real_state);
franka::RobotState* predictNextState(const franka::RobotState *, const franka::RobotState *);
franka::RobotState* predictNextState(const franka::RobotState *, const franka::RobotState *, const franka::RobotState *);
franka::RobotState* predictNextState(const franka::RobotState *, const franka::RobotState *, const franka::RobotState *, int prediction_count);
#endif
