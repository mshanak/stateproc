//
// Created by mahdi on 07.12.24.
//
#include "../../include/commons.h"


/**
The function calculates the Euclidean distance between two instances of RobotState.
The Euclidean distance is computed by taking the square root of the sum of the squared differences between corresponding components of the two states.
Specifically, it calculates the distance for three attributes: O_T_EE, O_dP_EE_d, and K_F_ext_hat_K, which represent arrays of different lengths.
 */
double measureDistanceBetweenTwoRobotState(franka::RobotState *predicted_state, franka::RobotState *real_state)
{
    double distance = 0.0;
    double diff = 0.0;

    for (size_t i = 0; i < 16; i++)
    {
        diff = predicted_state->O_T_EE[i] - real_state->O_T_EE[i];
        if (!std::isnan(diff))
        {
            distance += std::pow(diff, 2);
        }
    }
   //  //TODO:MAHDI:reenable
   //  for (size_t i = 0; i < 6; i++)
   //  {
   //      diff = predicted_state->O_dP_EE_d[i] - real_state->O_dP_EE_d[i];
   //      // distance += std::pow(predicted_state->O_dP_EE_d[i] - real_state->O_dP_EE_d[i], 2);
   //      if (!std::isnan(diff))
   //      {
   //          distance += std::pow(diff, 2);
   //      }
   //  }

   //  for (size_t i = 0; i < 6; i++)
   //  {
   //      diff = predicted_state->K_F_ext_hat_K[i] - real_state->K_F_ext_hat_K[i];
   //      if (!std::isnan(diff))
   //      {
   //          distance += std::pow(diff, 2);
   //      }
   //  }
   auto res=std::sqrt(distance);
   // std::cout << "\n** distance: "<< distance << " ,sqrt: "<<res<< std::endl;

    // Return the Euclidean distance (integer value)
    return res;
}

// Function to predict the next RobotState based on linear extrapolation of the last two RobotStates
franka::RobotState *predictNextState(const franka::RobotState *state1, const franka::RobotState *state2)
{
    franka::RobotState *predicted_state = new franka::RobotState{};
    predicted_state->robotID = state1->robotID;

//     std::cout << "predicting " << state1->robotID << " "<< state2->robotID << " " << predicted_state ->robotID<< std::endl;
    // Helper lambda to perform linear prediction
    auto linear_predict = [](double value1, double value2)
    {
        return value2 + (value2 - value1);
    };
    // Helper lambda to perform linear prediction
    auto linear_predict2 = [](double value1, double value2)
    {
        return value2 + (value2 - value1);
    };
        // Helper lambda to perform linear prediction
    auto linear_predict3 = [](double value1, double value2)
    {
        return value2 + (value2 - value1);
    };
    // Predict end-effector pose
    for (size_t i = 0; i < state1->O_T_EE.size(); ++i)
    {
        predicted_state->O_T_EE[i] = linear_predict(state1->O_T_EE[i], state2->O_T_EE[i]);
    }

    // Predict end-effector velocity
    for (size_t i = 0; i < state1->O_dP_EE_d.size(); ++i)
    {
        predicted_state->O_dP_EE_d[i] = linear_predict2(state1->O_dP_EE_d[i], state2->O_dP_EE_d[i]);
    }

    // Predict external force in task space
    for (size_t i = 0; i < state1->K_F_ext_hat_K.size(); ++i)
    {
        predicted_state->K_F_ext_hat_K[i] = linear_predict3(state1->K_F_ext_hat_K[i], state2->K_F_ext_hat_K[i]);
    }



    // Predict end-effector velocity
    // for (size_t i = 0; i < state1->O_dP_EE_d.size(); ++i)
    // {
    //     predicted_state->O_dP_EE_d[i] =  state2->O_dP_EE_d[i];
    // }

    // // Predict external force in task space
    // for (size_t i = 0; i < state1->K_F_ext_hat_K.size(); ++i)
    // {
    //     predicted_state->K_F_ext_hat_K[i] =  state2->K_F_ext_hat_K[i];
    // }

    return predicted_state;
}


franka::RobotState *predictNextState(const franka::RobotState *state1, const franka::RobotState *state2, const franka::RobotState *state3,int prediction_count) {
    // Allocate memory for the predicted state
    franka::RobotState *predicted_state = new franka::RobotState{};
    predicted_state->robotID = state1->robotID;
    if(prediction_count<1){
        prediction_count=1;
    }
    // Helper lambda to perform linear prediction using three states
    auto linear_predict_three = [](double value1, double value2, double value3,int prediction_count) {
        // Predict using weighted extrapolation
//        return value3 +( (value3 - value2) + 0.5 * (value3 - 2 * value2 + value1));
        return value3 +( (value3 - value2) + (value3 - 2 * value2 + value1))/(1+(prediction_count*0.01));
    };

    auto linear_predict_three2 = [](double value1, double value2, double value3) {
        // Predict using weighted extrapolation
        return value3 + (value3 - value2) + (value3 - 2 * value2 + value1);
      };

    auto linear_predict_three3 = [](double value1, double value2, double value3) {
        // Predict using weighted extrapolation
        return value3 + (value3 - value2) + (value3 - 2 * value2 + value1);
    };
//    // Predict end-effector pose
    for (size_t i = 0; i < state1->O_T_EE.size(); ++i) {
        predicted_state->O_T_EE[i] = linear_predict_three(state1->O_T_EE[i], state2->O_T_EE[i], state3->O_T_EE[i],prediction_count);
    }
//
    // Predict end-effector velocity
    for (size_t i = 0; i < state1->O_dP_EE_d.size(); ++i) {
        predicted_state->O_dP_EE_d[i] = linear_predict_three2(state1->O_dP_EE_d[i], state2->O_dP_EE_d[i], state3->O_dP_EE_d[i]);
    }
//
    // Predict external force in task space
    for (size_t i = 0; i < state1->K_F_ext_hat_K.size(); ++i) {
        predicted_state->K_F_ext_hat_K[i] = linear_predict_three3(state1->K_F_ext_hat_K[i], state2->K_F_ext_hat_K[i], state3->K_F_ext_hat_K[i]);
    }


////         Predict end-effector pose
//    for (size_t i = 0; i < state1->O_T_EE.size(); ++i) {
//        predicted_state->O_T_EE[i] = state3->O_T_EE[i];
//    }
//
////     Predict end-effector velocity
//    for (size_t i = 0; i < state1->O_dP_EE_d.size(); ++i) {
//        predicted_state->O_dP_EE_d[i] =  state3->O_dP_EE_d[i];
//    }

////     Predict external force in task space
//    for (size_t i = 0; i < state1->K_F_ext_hat_K.size(); ++i) {
//        predicted_state->K_F_ext_hat_K[i] =  state3->K_F_ext_hat_K[i];
//    }



    return predicted_state;
}
