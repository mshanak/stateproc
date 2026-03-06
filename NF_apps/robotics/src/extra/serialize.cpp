#include "../../include/serialize.h"

void json_add_in6_addr(json_object *jobj, const char *key, struct in6_addr addr)
{
    char str[INET6_ADDRSTRLEN];
    inet_ntop(AF_INET6, &addr, str, INET6_ADDRSTRLEN);
    json_object_object_add(jobj, key, json_object_new_string(str));
}
/* Robot state serialization*/

void json_add_array(json_object *jobj, const char *key, const std::array<double, 16> &arr)
{
    json_object *jarr = json_object_new_array();
    for (const auto &elem : arr)
    {
        json_object_array_add(jarr, json_object_new_double(elem));
    }
    json_object_object_add(jobj, key, jarr);
}

void json_add_array(json_object *jobj, const char *key, const std::array<double, 9> &arr)
{
    json_object *jarr = json_object_new_array();
    for (const auto &elem : arr)
    {
        json_object_array_add(jarr, json_object_new_double(elem));
    }
    json_object_object_add(jobj, key, jarr);
}

void json_add_array(json_object *jobj, const char *key, const std::array<double, 7> &arr)
{
    json_object *jarr = json_object_new_array();
    for (const auto &elem : arr)
    {
        json_object_array_add(jarr, json_object_new_double(elem));
    }
    json_object_object_add(jobj, key, jarr);
}

void json_add_array(json_object *jobj, const char *key, const std::array<double, 6> &arr)
{
    json_object *jarr = json_object_new_array();
    for (const auto &elem : arr)
    {
        json_object_array_add(jarr, json_object_new_double(elem));
    }
    json_object_object_add(jobj, key, jarr);
}

void json_add_array(json_object *jobj, const char *key, const std::array<double, 3> &arr)
{
    json_object *jarr = json_object_new_array();
    for (const auto &elem : arr)
    {
        json_object_array_add(jarr, json_object_new_double(elem));
    }
    json_object_object_add(jobj, key, jarr);
}

void json_add_array(json_object *jobj, const char *key, const std::array<double, 2> &arr)
{
    json_object *jarr = json_object_new_array();
    for (const auto &elem : arr)
    {
        json_object_array_add(jarr, json_object_new_double(elem));
    }
    json_object_object_add(jobj, key, jarr);
}

void json_add_robot_state(json_object *jstate, const franka::RobotState *state)
{
    json_add_array(jstate, "O_T_EE", state->O_T_EE);
    json_add_array(jstate, "O_T_EE_d", state->O_T_EE_d);
    json_add_array(jstate, "F_T_EE", state->F_T_EE);
    json_add_array(jstate, "F_T_NE", state->F_T_NE);
    json_add_array(jstate, "NE_T_EE", state->NE_T_EE);
    json_add_array(jstate, "EE_T_K", state->EE_T_K);
    json_object_object_add(jstate, "m_ee", json_object_new_double(state->m_ee));
    json_add_array(jstate, "I_ee", state->I_ee);
    json_add_array(jstate, "F_x_Cee", state->F_x_Cee);
    json_object_object_add(jstate, "m_load", json_object_new_double(state->m_load));
    json_add_array(jstate, "I_load", state->I_load);
    json_add_array(jstate, "F_x_Cload", state->F_x_Cload);
    json_object_object_add(jstate, "m_total", json_object_new_double(state->m_total));
    json_add_array(jstate, "I_total", state->I_total);
    json_add_array(jstate, "F_x_Ctotal", state->F_x_Ctotal);
    json_add_array(jstate, "elbow", state->elbow);
    json_add_array(jstate, "elbow_d", state->elbow_d);
    json_add_array(jstate, "elbow_c", state->elbow_c);
    json_add_array(jstate, "delbow_c", state->delbow_c);
    json_add_array(jstate, "ddelbow_c", state->ddelbow_c);
    json_add_array(jstate, "tau_J", state->tau_J);
    json_add_array(jstate, "tau_J_d", state->tau_J_d);
    json_add_array(jstate, "dtau_J", state->dtau_J);
    json_add_array(jstate, "q", state->q);
    json_add_array(jstate, "q_d", state->q_d);
    json_add_array(jstate, "dq", state->dq);
    json_add_array(jstate, "dq_d", state->dq_d);
    json_add_array(jstate, "ddq_d", state->ddq_d);
    json_add_array(jstate, "joint_contact", state->joint_contact);
    json_add_array(jstate, "cartesian_contact", state->cartesian_contact);
    json_add_array(jstate, "joint_collision", state->joint_collision);
    json_add_array(jstate, "cartesian_collision", state->cartesian_collision);
    json_add_array(jstate, "tau_ext_hat_filtered", state->tau_ext_hat_filtered);
    json_add_array(jstate, "O_F_ext_hat_K", state->O_F_ext_hat_K);
    json_add_array(jstate, "K_F_ext_hat_K", state->K_F_ext_hat_K);
    json_add_array(jstate, "O_dP_EE_d", state->O_dP_EE_d);
    json_add_array(jstate, "O_ddP_O", state->O_ddP_O);
    json_add_array(jstate, "O_T_EE_c", state->O_T_EE_c);
    json_add_array(jstate, "O_dP_EE_c", state->O_dP_EE_c);
    json_add_array(jstate, "O_ddP_EE_c", state->O_ddP_EE_c);
    json_add_array(jstate, "theta", state->theta);
    json_add_array(jstate, "dtheta", state->dtheta);
    json_object_object_add(jstate, "control_command_success_rate", json_object_new_double(state->control_command_success_rate));
    json_object_object_add(jstate, "robot_mode", json_object_new_int(static_cast<int>(state->robot_mode)));
    // json_object_object_add(jstate, "robotID", json_object_new_int(state->robotID));

    // json_object_object_add(jobj, key, jstate);
}

char *follower_serialize_state(const FollowerState *state, int msgid)
{
    json_object *jobj = json_object_new_object();

    json_object_object_add(jobj, "start_time", json_object_new_string(ctime(&state->start_time)));
    json_object_object_add(jobj, "last_pkt_time", json_object_new_string(ctime(&state->last_pkt_time)));
    json_object_object_add(jobj, "af", json_object_new_int(state->af));
    json_object_object_add(jobj, "cxid", json_object_new_int64(state->cxid));
    json_object_object_add(jobj, "hw_proto", json_object_new_int(state->hw_proto));
    json_object_object_add(jobj, "proto", json_object_new_int(state->proto));
    json_add_in6_addr(jobj, "s_ip", state->s_ip);
    json_add_in6_addr(jobj, "d_ip", state->d_ip);
    json_object_object_add(jobj, "s_port", json_object_new_int(state->s_port));
    json_object_object_add(jobj, "d_port", json_object_new_int(state->d_port));
    json_object_object_add(jobj, "s_total_pkts", json_object_new_int64(state->s_total_pkts));
    json_object_object_add(jobj, "s_total_bytes", json_object_new_int64(state->s_total_bytes));
    json_object_object_add(jobj, "d_total_pkts", json_object_new_int64(state->d_total_pkts));
    json_object_object_add(jobj, "d_total_bytes", json_object_new_int64(state->d_total_bytes));
    // json_add_robot_state(jobj, "last_robot_states[0]", state->last_robot_states[0]);

    // Serialize the last_robot_states array
    json_object *jrobot_states = json_object_new_array();
    for (int i = 0; i < 2; ++i)
    {
 		if(state->last_robot_states[i] != nullptr){
        json_object *jstate = json_object_new_object();
        json_add_robot_state(jstate, state->last_robot_states[i]);
        json_object_array_add(jrobot_states, jstate);
        }else{
          json_object *jstate = json_object_new_object();
          }
    }
    json_object_object_add(jobj, "last_robot_states", jrobot_states);

    // json_add_robot_state(jobj, "last_robot_states[1]", state->last_robot_states[1]);
    json_object_object_add(jobj, "RobotID", json_object_new_int(state->RobotID));

    json_object_object_add(jobj, "predictions_count", json_object_new_int(state->predictions_count));
    json_object_object_add(jobj, "last_recived_robotstate_time", json_object_new_int64(state->last_recived_robotstate_time));

    // Serialize the last_recived_robot_states
    if (state->last_recived_robot_states) {
        json_object *j_last_recived_robot_state = json_object_new_object();
        json_add_robot_state(j_last_recived_robot_state, state->last_recived_robot_states);
        json_object_object_add(jobj, "last_recived_robot_states", j_last_recived_robot_state);
    } else {
        json_object_object_add(jobj, "last_recived_robot_states", NULL);
    }





    const char *json_str = json_object_to_json_string_ext(jobj, JSON_C_TO_STRING_PRETTY);

    // Copy the JSON string to a new char array
    char *result = strdup(json_str);

    // Free the JSON object
    json_object_put(jobj);

    return result;
}

void deserialize_robot_state(struct json_object *j_robot_state, franka::RobotState &robot_state)
{
    // Deserialize O_T_EE
    struct json_object *j_O_T_EE;
    json_object_object_get_ex(j_robot_state, "O_T_EE", &j_O_T_EE);
    for (int i = 0; i < 16; ++i)
    {
        robot_state.O_T_EE[i] = json_object_get_double(json_object_array_get_idx(j_O_T_EE, i));
    }

    // Deserialize O_T_EE_d
    struct json_object *j_O_T_EE_d;
    json_object_object_get_ex(j_robot_state, "O_T_EE_d", &j_O_T_EE_d);
    for (int i = 0; i < 16; ++i)
    {
        robot_state.O_T_EE_d[i] = json_object_get_double(json_object_array_get_idx(j_O_T_EE_d, i));
    }

    // Deserialize F_T_EE
    struct json_object *j_F_T_EE;
    json_object_object_get_ex(j_robot_state, "F_T_EE", &j_F_T_EE);
    for (int i = 0; i < 16; ++i)
    {
        robot_state.F_T_EE[i] = json_object_get_double(json_object_array_get_idx(j_F_T_EE, i));
    }

    // Deserialize F_T_NE
    struct json_object *j_F_T_NE;
    json_object_object_get_ex(j_robot_state, "F_T_NE", &j_F_T_NE);
    for (int i = 0; i < 16; ++i)
    {
        robot_state.F_T_NE[i] = json_object_get_double(json_object_array_get_idx(j_F_T_NE, i));
    }

    // Deserialize NE_T_EE
    struct json_object *j_NE_T_EE;
    json_object_object_get_ex(j_robot_state, "NE_T_EE", &j_NE_T_EE);
    for (int i = 0; i < 16; ++i)
    {
        robot_state.NE_T_EE[i] = json_object_get_double(json_object_array_get_idx(j_NE_T_EE, i));
    }

    // Deserialize EE_T_K
    struct json_object *j_EE_T_K;
    json_object_object_get_ex(j_robot_state, "EE_T_K", &j_EE_T_K);
    for (int i = 0; i < 16; ++i)
    {
        robot_state.EE_T_K[i] = json_object_get_double(json_object_array_get_idx(j_EE_T_K, i));
    }

    // Deserialize m_ee
    struct json_object *j_m_ee;
    json_object_object_get_ex(j_robot_state, "m_ee", &j_m_ee);
    robot_state.m_ee = json_object_get_double(j_m_ee);

    // Deserialize I_ee
    struct json_object *j_I_ee;
    json_object_object_get_ex(j_robot_state, "I_ee", &j_I_ee);
    for (int i = 0; i < 9; ++i)
    {
        robot_state.I_ee[i] = json_object_get_double(json_object_array_get_idx(j_I_ee, i));
    }

    // Deserialize F_x_Cee
    struct json_object *j_F_x_Cee;
    json_object_object_get_ex(j_robot_state, "F_x_Cee", &j_F_x_Cee);
    for (int i = 0; i < 3; ++i)
    {
        robot_state.F_x_Cee[i] = json_object_get_double(json_object_array_get_idx(j_F_x_Cee, i));
    }

    // Deserialize m_load
    struct json_object *j_m_load;
    json_object_object_get_ex(j_robot_state, "m_load", &j_m_load);
    robot_state.m_load = json_object_get_double(j_m_load);

    // Deserialize I_load
    struct json_object *j_I_load;
    json_object_object_get_ex(j_robot_state, "I_load", &j_I_load);
    for (int i = 0; i < 9; ++i)
    {
        robot_state.I_load[i] = json_object_get_double(json_object_array_get_idx(j_I_load, i));
    }

    // Deserialize F_x_Cload
    struct json_object *j_F_x_Cload;
    json_object_object_get_ex(j_robot_state, "F_x_Cload", &j_F_x_Cload);
    for (int i = 0; i < 3; ++i)
    {
        robot_state.F_x_Cload[i] = json_object_get_double(json_object_array_get_idx(j_F_x_Cload, i));
    }

    // Deserialize m_total
    struct json_object *j_m_total;
    json_object_object_get_ex(j_robot_state, "m_total", &j_m_total);
    robot_state.m_total = json_object_get_double(j_m_total);

    // Deserialize I_total
    struct json_object *j_I_total;
    json_object_object_get_ex(j_robot_state, "I_total", &j_I_total);
    for (int i = 0; i < 9; ++i)
    {
        robot_state.I_total[i] = json_object_get_double(json_object_array_get_idx(j_I_total, i));
    }

    // Deserialize F_x_Ctotal
    struct json_object *j_F_x_Ctotal;
    json_object_object_get_ex(j_robot_state, "F_x_Ctotal", &j_F_x_Ctotal);
    for (int i = 0; i < 3; ++i)
    {
        robot_state.F_x_Ctotal[i] = json_object_get_double(json_object_array_get_idx(j_F_x_Ctotal, i));
    }

    // Deserialize elbow
    struct json_object *j_elbow;
    json_object_object_get_ex(j_robot_state, "elbow", &j_elbow);
    for (int i = 0; i < 2; ++i)
    {
        robot_state.elbow[i] = json_object_get_double(json_object_array_get_idx(j_elbow, i));
    }

    // Deserialize elbow_d
    struct json_object *j_elbow_d;
    json_object_object_get_ex(j_robot_state, "elbow_d", &j_elbow_d);
    for (int i = 0; i < 2; ++i)
    {
        robot_state.elbow_d[i] = json_object_get_double(json_object_array_get_idx(j_elbow_d, i));
    }

    // Deserialize elbow_c
    struct json_object *j_elbow_c;
    json_object_object_get_ex(j_robot_state, "elbow_c", &j_elbow_c);
    for (int i = 0; i < 2; ++i)
    {
        robot_state.elbow_c[i] = json_object_get_double(json_object_array_get_idx(j_elbow_c, i));
    }

    // Deserialize delbow_c
    struct json_object *j_delbow_c;
    json_object_object_get_ex(j_robot_state, "delbow_c", &j_delbow_c);
    for (int i = 0; i < 2; ++i)
    {
        robot_state.delbow_c[i] = json_object_get_double(json_object_array_get_idx(j_delbow_c, i));
    }

    // Deserialize ddelbow_c
    struct json_object *j_ddelbow_c;
    json_object_object_get_ex(j_robot_state, "ddelbow_c", &j_ddelbow_c);
    for (int i = 0; i < 2; ++i)
    {
        robot_state.ddelbow_c[i] = json_object_get_double(json_object_array_get_idx(j_ddelbow_c, i));
    }

    // Deserialize tau_J
    struct json_object *j_tau_J;
    json_object_object_get_ex(j_robot_state, "tau_J", &j_tau_J);
    for (int i = 0; i < 7; ++i)
    {
        robot_state.tau_J[i] = json_object_get_double(json_object_array_get_idx(j_tau_J, i));
    }

    // Deserialize tau_J_d
    struct json_object *j_tau_J_d;
    json_object_object_get_ex(j_robot_state, "tau_J_d", &j_tau_J_d);
    for (int i = 0; i < 7; ++i)
    {
        robot_state.tau_J_d[i] = json_object_get_double(json_object_array_get_idx(j_tau_J_d, i));
    }

    // Deserialize dtau_J
    struct json_object *j_dtau_J;
    json_object_object_get_ex(j_robot_state, "dtau_J", &j_dtau_J);
    for (int i = 0; i < 7; ++i)
    {
        robot_state.dtau_J[i] = json_object_get_double(json_object_array_get_idx(j_dtau_J, i));
    }

    // Deserialize q
    struct json_object *j_q;
    json_object_object_get_ex(j_robot_state, "q", &j_q);
    for (int i = 0; i < 7; ++i)
    {
        robot_state.q[i] = json_object_get_double(json_object_array_get_idx(j_q, i));
    }

    // Deserialize q_d
    struct json_object *j_q_d;
    json_object_object_get_ex(j_robot_state, "q_d", &j_q_d);
    for (int i = 0; i < 7; ++i)
    {
        robot_state.q_d[i] = json_object_get_double(json_object_array_get_idx(j_q_d, i));
    }

    // Deserialize dq
    struct json_object *j_dq;
    json_object_object_get_ex(j_robot_state, "dq", &j_dq);
    for (int i = 0; i < 7; ++i)
    {
        robot_state.dq[i] = json_object_get_double(json_object_array_get_idx(j_dq, i));
    }

    // Deserialize dq_d
    struct json_object *j_dq_d;
    json_object_object_get_ex(j_robot_state, "dq_d", &j_dq_d);
    for (int i = 0; i < 7; ++i)
    {
        robot_state.dq_d[i] = json_object_get_double(json_object_array_get_idx(j_dq_d, i));
    }

    // Deserialize ddq_d
    struct json_object *j_ddq_d;
    json_object_object_get_ex(j_robot_state, "ddq_d", &j_ddq_d);
    for (int i = 0; i < 7; ++i)
    {
        robot_state.ddq_d[i] = json_object_get_double(json_object_array_get_idx(j_ddq_d, i));
    }

    // Deserialize joint_contact
    struct json_object *j_joint_contact;
    json_object_object_get_ex(j_robot_state, "joint_contact", &j_joint_contact);
    for (int i = 0; i < 7; ++i)
    {
        robot_state.joint_contact[i] = json_object_get_double(json_object_array_get_idx(j_joint_contact, i));
    }

    // Deserialize cartesian_contact
    struct json_object *j_cartesian_contact;
    json_object_object_get_ex(j_robot_state, "cartesian_contact", &j_cartesian_contact);
    for (int i = 0; i < 6; ++i)
    {
        robot_state.cartesian_contact[i] = json_object_get_double(json_object_array_get_idx(j_cartesian_contact, i));
    }

    // Deserialize joint_collision
    struct json_object *j_joint_collision;
    json_object_object_get_ex(j_robot_state, "joint_collision", &j_joint_collision);
    for (int i = 0; i < 7; ++i)
    {
        robot_state.joint_collision[i] = json_object_get_double(json_object_array_get_idx(j_joint_collision, i));
    }

    // Deserialize cartesian_collision
    struct json_object *j_cartesian_collision;
    json_object_object_get_ex(j_robot_state, "cartesian_collision", &j_cartesian_collision);
    for (int i = 0; i < 6; ++i)
    {
        robot_state.cartesian_collision[i] = json_object_get_double(json_object_array_get_idx(j_cartesian_collision, i));
    }

    // Deserialize tau_ext_hat_filtered
    struct json_object *j_tau_ext_hat_filtered;
    json_object_object_get_ex(j_robot_state, "tau_ext_hat_filtered", &j_tau_ext_hat_filtered);
    for (int i = 0; i < 7; ++i)
    {
        robot_state.tau_ext_hat_filtered[i] = json_object_get_double(json_object_array_get_idx(j_tau_ext_hat_filtered, i));
    }

    // Deserialize O_F_ext_hat_K
    struct json_object *j_O_F_ext_hat_K;
    json_object_object_get_ex(j_robot_state, "O_F_ext_hat_K", &j_O_F_ext_hat_K);
    for (int i = 0; i < 6; ++i)
    {
        robot_state.O_F_ext_hat_K[i] = json_object_get_double(json_object_array_get_idx(j_O_F_ext_hat_K, i));
    }

    // Deserialize K_F_ext_hat_K
    struct json_object *j_K_F_ext_hat_K;
    json_object_object_get_ex(j_robot_state, "K_F_ext_hat_K", &j_K_F_ext_hat_K);
    for (int i = 0; i < 6; ++i)
    {
        robot_state.K_F_ext_hat_K[i] = json_object_get_double(json_object_array_get_idx(j_K_F_ext_hat_K, i));
    }

    // Deserialize O_dP_EE_d
    struct json_object *j_O_dP_EE_d;
    json_object_object_get_ex(j_robot_state, "O_dP_EE_d", &j_O_dP_EE_d);
    for (int i = 0; i < 6; ++i)
    {
        robot_state.O_dP_EE_d[i] = json_object_get_double(json_object_array_get_idx(j_O_dP_EE_d, i));
    }

    // Deserialize O_ddP_O
    struct json_object *j_O_ddP_O;
    json_object_object_get_ex(j_robot_state, "O_ddP_O", &j_O_ddP_O);
    for (int i = 0; i < 3; ++i)
    {
        robot_state.O_ddP_O[i] = json_object_get_double(json_object_array_get_idx(j_O_ddP_O, i));
    }

    // Deserialize O_T_EE_c
    struct json_object *j_O_T_EE_c;
    json_object_object_get_ex(j_robot_state, "O_T_EE_c", &j_O_T_EE_c);
    for (int i = 0; i < 16; ++i)
    {
        robot_state.O_T_EE_c[i] = json_object_get_double(json_object_array_get_idx(j_O_T_EE_c, i));
    }

    // Deserialize O_dP_EE_c
    struct json_object *j_O_dP_EE_c;
    json_object_object_get_ex(j_robot_state, "O_dP_EE_c", &j_O_dP_EE_c);
    for (int i = 0; i < 6; ++i)
    {
        robot_state.O_dP_EE_c[i] = json_object_get_double(json_object_array_get_idx(j_O_dP_EE_c, i));
    }

    // Deserialize O_ddP_EE_c
    struct json_object *j_O_ddP_EE_c;
    json_object_object_get_ex(j_robot_state, "O_ddP_EE_c", &j_O_ddP_EE_c);
    for (int i = 0; i < 6; ++i)
    {
        robot_state.O_ddP_EE_c[i] = json_object_get_double(json_object_array_get_idx(j_O_ddP_EE_c, i));
    }

    // Deserialize theta
    struct json_object *j_theta;
    json_object_object_get_ex(j_robot_state, "theta", &j_theta);
    for (int i = 0; i < 7; ++i)
    {
        robot_state.theta[i] = json_object_get_double(json_object_array_get_idx(j_theta, i));
    }

    // Deserialize dtheta
    struct json_object *j_dtheta;
    json_object_object_get_ex(j_robot_state, "dtheta", &j_dtheta);
    for (int i = 0; i < 7; ++i)
    {
        robot_state.dtheta[i] = json_object_get_double(json_object_array_get_idx(j_dtheta, i));
    }

    // Deserialize control_command_success_rate
    struct json_object *j_control_command_success_rate;
    json_object_object_get_ex(j_robot_state, "control_command_success_rate", &j_control_command_success_rate);
    robot_state.control_command_success_rate = json_object_get_double(j_control_command_success_rate);

    // Deserialize robot_mode
    struct json_object *j_robot_mode;
    json_object_object_get_ex(j_robot_state, "robot_mode", &j_robot_mode);
    robot_state.robot_mode = static_cast<RobotMode>(json_object_get_int(j_robot_mode));

    // Deserialize robotID
    struct json_object *j_robotID;
    json_object_object_get_ex(j_robot_state, "robotID", &j_robotID);
    robot_state.robotID = json_object_get_int(j_robotID);
}

FollowerState follower_deserialize_state(const char *buffer)
{
    // Parse the JSON from the char* buffer using json-c
    struct json_object *parsed_json = json_tokener_parse(buffer);

    // Create a FollowerState object and fill in the data
    FollowerState follower_state;

    // Extract and set start_time
    struct json_object *j_start_time;
    json_object_object_get_ex(parsed_json, "start_time", &j_start_time);
    follower_state.start_time = (time_t)json_object_get_int64(j_start_time);

    // Extract and set last_pkt_time
    struct json_object *j_last_pkt_time;
    json_object_object_get_ex(parsed_json, "last_pkt_time", &j_last_pkt_time);
    follower_state.last_pkt_time = (time_t)json_object_get_int64(j_last_pkt_time);

    // Extract and set af
    struct json_object *j_af;
    json_object_object_get_ex(parsed_json, "af", &j_af);
    follower_state.af = (uint32_t)json_object_get_int(j_af);

    // Extract and set cxid
    struct json_object *j_cxid;
    json_object_object_get_ex(parsed_json, "cxid", &j_cxid);
    follower_state.cxid = (uint64_t)json_object_get_int64(j_cxid);

    // Extract and set hw_proto
    struct json_object *j_hw_proto;
    json_object_object_get_ex(parsed_json, "hw_proto", &j_hw_proto);
    follower_state.hw_proto = (uint16_t)json_object_get_int(j_hw_proto);

    // Extract and set proto
    struct json_object *j_proto;
    json_object_object_get_ex(parsed_json, "proto", &j_proto);
    follower_state.proto = (uint8_t)json_object_get_int(j_proto);

    // Extract and set s_ip
    struct json_object *j_s_ip;
    json_object_object_get_ex(parsed_json, "s_ip", &j_s_ip);
    const char *s_ip_str = json_object_get_string(j_s_ip);
    inet_pton(AF_INET6, s_ip_str, &follower_state.s_ip);

    // Extract and set d_ip
    struct json_object *j_d_ip;
    json_object_object_get_ex(parsed_json, "d_ip", &j_d_ip);
    const char *d_ip_str = json_object_get_string(j_d_ip);
    inet_pton(AF_INET6, d_ip_str, &follower_state.d_ip);

    // Extract and set s_port
    struct json_object *j_s_port;
    json_object_object_get_ex(parsed_json, "s_port", &j_s_port);
    follower_state.s_port = (uint16_t)json_object_get_int(j_s_port);

    // Extract and set d_port
    struct json_object *j_d_port;
    json_object_object_get_ex(parsed_json, "d_port", &j_d_port);
    follower_state.d_port = (uint16_t)json_object_get_int(j_d_port);

    // Extract and set s_total_pkts
    struct json_object *j_s_total_pkts;
    json_object_object_get_ex(parsed_json, "s_total_pkts", &j_s_total_pkts);
    follower_state.s_total_pkts = (uint64_t)json_object_get_int64(j_s_total_pkts);

    // Extract and set s_total_bytes
    struct json_object *j_s_total_bytes;
    json_object_object_get_ex(parsed_json, "s_total_bytes", &j_s_total_bytes);
    follower_state.s_total_bytes = (uint64_t)json_object_get_int64(j_s_total_bytes);

    // Extract and set d_total_pkts
    struct json_object *j_d_total_pkts;
    json_object_object_get_ex(parsed_json, "d_total_pkts", &j_d_total_pkts);
    follower_state.d_total_pkts = (uint64_t)json_object_get_int64(j_d_total_pkts);

    // Extract and set d_total_bytes
    struct json_object *j_d_total_bytes;
    json_object_object_get_ex(parsed_json, "d_total_bytes", &j_d_total_bytes);
    follower_state.d_total_bytes = (uint64_t)json_object_get_int64(j_d_total_bytes);

    // Extract and set last_robot_states
    struct json_object *j_last_robot_states;
    json_object_object_get_ex(parsed_json, "last_robot_states", &j_last_robot_states);
    for (int i = 0; i < 2; ++i)
    {
        struct json_object *j_robot_state;
        if (json_object_array_get_idx(j_last_robot_states, i) != NULL)
        {
            j_robot_state = json_object_array_get_idx(j_last_robot_states, i);
            follower_state.last_robot_states[i] = new franka::RobotState;
            deserialize_robot_state(j_robot_state, *follower_state.last_robot_states[i]);
        }
        else
        {
            follower_state.last_robot_states[i] = nullptr;
        }
    }
    // Extract and set last_recived_robot_states
    struct json_object *j_last_recived_robot_states;
    json_object_object_get_ex(parsed_json, "last_recived_robot_states", &j_last_recived_robot_states);
    if (j_last_recived_robot_states) {
        follower_state.last_recived_robot_states = new franka::RobotState;
        deserialize_robot_state(j_last_recived_robot_states, *follower_state.last_recived_robot_states);
    } else {
        follower_state.last_recived_robot_states = nullptr;
    }

    // Extract and set RobotID
    struct json_object *j_RobotID;
    json_object_object_get_ex(parsed_json, "RobotID", &j_RobotID);
    follower_state.RobotID = json_object_get_int(j_RobotID);

    // Extract and set predictions_count
    struct json_object *j_predictions_count;
    json_object_object_get_ex(parsed_json, "predictions_count", &j_predictions_count);
    follower_state.predictions_count = json_object_get_int(j_predictions_count);

    // Extract and set last_recived_robotstate_time
    struct json_object *j_last_recived_robotstate_time;
    json_object_object_get_ex(parsed_json, "last_recived_robotstate_time", &j_last_recived_robotstate_time);
    follower_state.last_recived_robotstate_time = (time_t)json_object_get_int64(j_last_recived_robotstate_time);


    // Free JSON object
    json_object_put(parsed_json);

    return follower_state;
}


//  for serilizeing json from the client py code



void parse_robotstate_from_json_data(const std::string& json_str, franka::RobotState& robot_state) {
    json j = json::parse(json_str);

    json_to_array_inplace(j["O_T_EE"], robot_state.O_T_EE);
    json_to_array_inplace(j["O_T_EE_d"], robot_state.O_T_EE_d);
    json_to_array_inplace(j["F_T_EE"], robot_state.F_T_EE);
    json_to_array_inplace(j["F_T_NE"], robot_state.F_T_NE);
    json_to_array_inplace(j["NE_T_EE"], robot_state.NE_T_EE);
    json_to_array_inplace(j["EE_T_K"], robot_state.EE_T_K);

    robot_state.m_ee = j["m_ee"].get<double>();
    json_to_array_inplace(j["I_ee"], robot_state.I_ee);
    json_to_array_inplace(j["F_x_Cee"], robot_state.F_x_Cee);

    robot_state.m_load = j["m_load"].get<double>();
    json_to_array_inplace(j["I_load"], robot_state.I_load);
    json_to_array_inplace(j["F_x_Cload"], robot_state.F_x_Cload);

    robot_state.m_total = j["m_total"].get<double>();
    json_to_array_inplace(j["I_total"], robot_state.I_total);
    json_to_array_inplace(j["F_x_Ctotal"], robot_state.F_x_Ctotal);

    json_to_array_inplace(j["elbow"], robot_state.elbow);
    json_to_array_inplace(j["elbow_d"], robot_state.elbow_d);
    json_to_array_inplace(j["elbow_c"], robot_state.elbow_c);
    json_to_array_inplace(j["delbow_c"], robot_state.delbow_c);
    json_to_array_inplace(j["ddelbow_c"], robot_state.ddelbow_c);

    json_to_array_inplace(j["tau_J"], robot_state.tau_J);
    json_to_array_inplace(j["tau_J_d"], robot_state.tau_J_d);
    json_to_array_inplace(j["dtau_J"], robot_state.dtau_J);
    json_to_array_inplace(j["q"], robot_state.q);
    json_to_array_inplace(j["q_d"], robot_state.q_d);
    json_to_array_inplace(j["dq"], robot_state.dq);
    json_to_array_inplace(j["dq_d"], robot_state.dq_d);
    json_to_array_inplace(j["ddq_d"], robot_state.ddq_d);

    json_to_array_inplace(j["joint_contact"], robot_state.joint_contact);
    json_to_array_inplace(j["cartesian_contact"], robot_state.cartesian_contact);
    json_to_array_inplace(j["joint_collision"], robot_state.joint_collision);
    json_to_array_inplace(j["cartesian_collision"], robot_state.cartesian_collision);

    json_to_array_inplace(j["tau_ext_hat_filtered"], robot_state.tau_ext_hat_filtered);
    json_to_array_inplace(j["O_F_ext_hat_K"], robot_state.O_F_ext_hat_K);
    json_to_array_inplace(j["K_F_ext_hat_K"], robot_state.K_F_ext_hat_K);

    json_to_array_inplace(j["O_dP_EE_d"], robot_state.O_dP_EE_d);
    json_to_array_inplace(j["O_ddP_O"], robot_state.O_ddP_O);
    json_to_array_inplace(j["O_T_EE_c"], robot_state.O_T_EE_c);
    json_to_array_inplace(j["O_dP_EE_c"], robot_state.O_dP_EE_c);
    json_to_array_inplace(j["O_ddP_EE_c"], robot_state.O_ddP_EE_c);

    json_to_array_inplace(j["theta"], robot_state.theta);
    json_to_array_inplace(j["dtheta"], robot_state.dtheta);

    robot_state.control_command_success_rate = j["control_command_success_rate"].get<double>();
    robot_state.robot_mode = static_cast<RobotMode>(j["robot_mode"].get<int>());
    robot_state.robotID = j["robotID"].get<int>();
}
