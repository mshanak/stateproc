import numpy as np
import json
# import cbor2
class RobotState:
    def __init__(self):
        self.O_T_EE = np.zeros((16,), dtype=np.float64)
        self.O_T_EE_d = np.zeros((16,), dtype=np.float64)
        self.F_T_EE = np.zeros((16,), dtype=np.float64)
        self.F_T_NE = np.zeros((16,), dtype=np.float64)
        self.NE_T_EE = np.zeros((16,), dtype=np.float64)
        self.EE_T_K = np.zeros((16,), dtype=np.float64)

        self.m_ee = 0.0
        self.I_ee = np.zeros((9,), dtype=np.float64)
        self.F_x_Cee = np.zeros((3,), dtype=np.float64)

        self.m_load = 0.0
        self.I_load = np.zeros((9,), dtype=np.float64)
        self.F_x_Cload = np.zeros((3,), dtype=np.float64)

        self.m_total = 0.0
        self.I_total = np.zeros((9,), dtype=np.float64)
        self.F_x_Ctotal = np.zeros((3,), dtype=np.float64)

        self.elbow = np.zeros((2,), dtype=np.float64)
        self.elbow_d = np.zeros((2,), dtype=np.float64)
        self.elbow_c = np.zeros((2,), dtype=np.float64)
        self.delbow_c = np.zeros((2,), dtype=np.float64)
        self.ddelbow_c = np.zeros((2,), dtype=np.float64)

        self.tau_J = np.zeros((7,), dtype=np.float64)
        self.tau_J_d = np.zeros((7,), dtype=np.float64)
        self.dtau_J = np.zeros((7,), dtype=np.float64)
        self.q = np.zeros((7,), dtype=np.float64)
        self.q_d = np.zeros((7,), dtype=np.float64)
        self.dq = np.zeros((7,), dtype=np.float64)
        self.dq_d = np.zeros((7,), dtype=np.float64)
        self.ddq_d = np.zeros((7,), dtype=np.float64)

        self.joint_contact = np.zeros((7,), dtype=np.float64)
        self.cartesian_contact = np.zeros((6,), dtype=np.float64)
        self.joint_collision = np.zeros((7,), dtype=np.float64)
        self.cartesian_collision = np.zeros((6,), dtype=np.float64)

        self.tau_ext_hat_filtered = np.zeros((7,), dtype=np.float64)
        self.O_F_ext_hat_K = np.zeros((6,), dtype=np.float64)
        self.K_F_ext_hat_K = np.zeros((6,), dtype=np.float64)

        self.O_dP_EE_d = np.zeros((6,), dtype=np.float64)
        self.O_ddP_O = np.zeros((3,), dtype=np.float64)

        self.O_T_EE_c = np.zeros((16,), dtype=np.float64)
        self.O_dP_EE_c = np.zeros((6,), dtype=np.float64)
        self.O_ddP_EE_c = np.zeros((6,), dtype=np.float64)

        self.theta = np.zeros((7,), dtype=np.float64)
        self.dtheta = np.zeros((7,), dtype=np.float64)

        self.control_command_success_rate = 0.0
        self.robot_mode = 0
        self.robotID = 0


    def to_bytes(self):
            import struct

            # Little-endian format string
            format_string = (
                '<'    # Little-endian
                '16d'  # O_T_EE
                '16d'  # O_T_EE_d
                '16d'  # F_T_EE
                '16d'  # F_T_NE
                '16d'  # NE_T_EE
                '16d'  # EE_T_K
                'd'    # m_ee
                '9d'   # I_ee
                '3d'   # F_x_Cee
                'd'    # m_load
                '9d'   # I_load
                '3d'   # F_x_Cload
                'd'    # m_total
                '9d'   # I_total
                '3d'   # F_x_Ctotal
                '2d'   # elbow
                '2d'   # elbow_d
                '2d'   # elbow_c
                '2d'   # delbow_c
                '2d'   # ddelbow_c
                '7d'   # tau_J
                '7d'   # tau_J_d
                '7d'   # dtau_J
                '7d'   # q
                '7d'   # q_d
                '7d'   # dq
                '7d'   # dq_d
                '7d'   # ddq_d
                '7d'   # joint_contact
                '6d'   # cartesian_contact
                '7d'   # joint_collision
                '6d'   # cartesian_collision
                '7d'   # tau_ext_hat_filtered
                '6d'   # O_F_ext_hat_K
                '6d'   # K_F_ext_hat_K
                '6d'   # O_dP_EE_d
                '3d'   # O_ddP_O
                '16d'  # O_T_EE_c
                '6d'   # O_dP_EE_c
                '6d'   # O_ddP_EE_c
                '7d'   # theta
                '7d'   # dtheta
                'd'    # control_command_success_rate
                'i'    # robot_mode
                'i'    # robotID
            )

            # Flatten NumPy arrays
            values = (
                *self.O_T_EE.flat,
                *self.O_T_EE_d.flat,
                *self.F_T_EE.flat,
                *self.F_T_NE.flat,
                *self.NE_T_EE.flat,
                *self.EE_T_K.flat,
                self.m_ee,
                *self.I_ee.flat,
                *self.F_x_Cee.flat,
                self.m_load,
                *self.I_load.flat,
                *self.F_x_Cload.flat,
                self.m_total,
                *self.I_total.flat,
                *self.F_x_Ctotal.flat,
                *self.elbow.flat,
                *self.elbow_d.flat,
                *self.elbow_c.flat,
                *self.delbow_c.flat,
                *self.ddelbow_c.flat,
                *self.tau_J.flat,
                *self.tau_J_d.flat,
                *self.dtau_J.flat,
                *self.q.flat,
                *self.q_d.flat,
                *self.dq.flat,
                *self.dq_d.flat,
                *self.ddq_d.flat,
                *self.joint_contact.flat,
                *self.cartesian_contact.flat,
                *self.joint_collision.flat,
                *self.cartesian_collision.flat,
                *self.tau_ext_hat_filtered.flat,
                *self.O_F_ext_hat_K.flat,
                *self.K_F_ext_hat_K.flat,
                *self.O_dP_EE_d.flat,
                *self.O_ddP_O.flat,
                *self.O_T_EE_c.flat,
                *self.O_dP_EE_c.flat,
                *self.O_ddP_EE_c.flat,
                *self.theta.flat,
                *self.dtheta.flat,
                self.control_command_success_rate,
                self.robot_mode,
                self.robotID,
            )

            # Pack values using struct
            return struct.pack(format_string, *values)

    def update_from_dataset(self, pos, vel, F, rID):
            # Update transformation matrix (O_T_EE)
            self.O_T_EE[12] = pos[0]  # Use the last position x for translation component
            self.O_T_EE[13] = pos[1]  # Use the last position for translation component
            self.O_T_EE[14] = pos[2]  # Use the last position for translation component

            # self.O_T_EE_d[:3, 3] = pos[:, -1]  # Similar mapping for the desired end-effector state
            self.O_T_EE_d[12] = pos[0]  # Use the last position x for translation component
            self.O_T_EE_d[13] = pos[1]  # Use the last position for translation component
            self.O_T_EE_d[14] = pos[2]  # Use the last position for translation component

            # Update velocity (dP_EE)
            self.O_dP_EE_d[0] = vel[0]  # Linear velocity
            self.O_dP_EE_d[1] = vel[1]  # Linear velocity
            self.O_dP_EE_d[2] = vel[2]  # Linear velocity

            # Update estimated external wrench (K_F_ext_hat_K)
            self.K_F_ext_hat_K[0] = F[0]  # External force
            self.K_F_ext_hat_K[1] = F[1]  # External force
            self.K_F_ext_hat_K[2] = F[2]  # External force
            self.robotID = rID
            # # Update transformation matrix (O_T_EE)
            # self.O_T_EE[12] = rID  # Use the last position x for translation component
            # self.O_T_EE[13] =rID  # Use the last position for translation component
            # self.O_T_EE[14] = rID  # Use the last position for translation component

            # # self.O_T_EE_d[:3, 3] = pos[:, -1]  # Similar mapping for the desired end-effector state
            # self.O_T_EE_d[12] = rID  # Use the last position x for translation component
            # self.O_T_EE_d[13] = rID  # Use the last position for translation component
            # self.O_T_EE_d[14] = rID  # Use the last position for translation component

            # # Update velocity (dP_EE)
            # self.O_dP_EE_d[0] = rID  # Linear velocity
            # self.O_dP_EE_d[1] = rID  # Linear velocity
            # self.O_dP_EE_d[2] = rID  # Linear velocity

            # # Update estimated external wrench (K_F_ext_hat_K)
            # self.K_F_ext_hat_K[0] = rID  # External force
            # self.K_F_ext_hat_K[1] = rID  # External force
            # self.K_F_ext_hat_K[2] = rID  # External force
            # self.robotID = rID

    def to_json(self):
        # Convert all arrays to lists for JSON serialization
        data_dict = {
            "O_T_EE": self.O_T_EE.tolist(),
            "O_T_EE_d": self.O_T_EE_d.tolist(),
            "F_T_EE": self.F_T_EE.tolist(),
            "F_T_NE": self.F_T_NE.tolist(),
            "NE_T_EE": self.NE_T_EE.tolist(),
            "EE_T_K": self.EE_T_K.tolist(),
            "m_ee": self.m_ee,
            "I_ee": self.I_ee.tolist(),
            "F_x_Cee": self.F_x_Cee.tolist(),
            "m_load": self.m_load,
            "I_load": self.I_load.tolist(),
            "F_x_Cload": self.F_x_Cload.tolist(),
            "m_total": self.m_total,
            "I_total": self.I_total.tolist(),
            "F_x_Ctotal": self.F_x_Ctotal.tolist(),
            "elbow": self.elbow.tolist(),
            "elbow_d": self.elbow_d.tolist(),
            "elbow_c": self.elbow_c.tolist(),
            "delbow_c": self.delbow_c.tolist(),
            "ddelbow_c": self.ddelbow_c.tolist(),
            "tau_J": self.tau_J.tolist(),
            "tau_J_d": self.tau_J_d.tolist(),
            "dtau_J": self.dtau_J.tolist(),
            "q": self.q.tolist(),
            "q_d": self.q_d.tolist(),
            "dq": self.dq.tolist(),
            "dq_d": self.dq_d.tolist(),
            "ddq_d": self.ddq_d.tolist(),
            "joint_contact": self.joint_contact.tolist(),
            "cartesian_contact": self.cartesian_contact.tolist(),
            "joint_collision": self.joint_collision.tolist(),
            "cartesian_collision": self.cartesian_collision.tolist(),
            "tau_ext_hat_filtered": self.tau_ext_hat_filtered.tolist(),
            "O_F_ext_hat_K": self.O_F_ext_hat_K.tolist(),
            "K_F_ext_hat_K": self.K_F_ext_hat_K.tolist(),
            "O_dP_EE_d": self.O_dP_EE_d.tolist(),
            "O_ddP_O": self.O_ddP_O.tolist(),
            "O_T_EE_c": self.O_T_EE_c.tolist(),
            "O_dP_EE_c": self.O_dP_EE_c.tolist(),
            "O_ddP_EE_c": self.O_ddP_EE_c.tolist(),
            "theta": self.theta.tolist(),
            "dtheta": self.dtheta.tolist(),
            "control_command_success_rate": self.control_command_success_rate,
            "robot_mode": self.robot_mode,
            "robotID": self.robotID
        }

        return json.dumps(data_dict)  # Convert dictionary to JSON string

    def print_state(self):
                # Helper function to convert arrays to space-separated strings
                def arr_str(arr):
                    return " ".join(map(str, arr))

                print(f"O_T_EE: {arr_str(self.O_T_EE)}")
                print(f"O_T_EE_d: {arr_str(self.O_T_EE_d)}")
                print(f"F_T_EE: {arr_str(self.F_T_EE)}")
                print(f"F_T_NE: {arr_str(self.F_T_NE)}")
                print(f"NE_T_EE: {arr_str(self.NE_T_EE)}")
                print(f"EE_T_K: {arr_str(self.EE_T_K)}")

                print(f"m_ee: {self.m_ee}")
                print(f"I_ee: {arr_str(self.I_ee)}")
                print(f"F_x_Cee: {arr_str(self.F_x_Cee)}")

                print(f"m_load: {self.m_load}")
                print(f"I_load: {arr_str(self.I_load)}")
                print(f"F_x_Cload: {arr_str(self.F_x_Cload)}")

                print(f"m_total: {self.m_total}")
                print(f"I_total: {arr_str(self.I_total)}")
                print(f"F_x_Ctotal: {arr_str(self.F_x_Ctotal)}")

                print(f"elbow: {arr_str(self.elbow)}")
                print(f"elbow_d: {arr_str(self.elbow_d)}")
                print(f"elbow_c: {arr_str(self.elbow_c)}")
                print(f"delbow_c: {arr_str(self.delbow_c)}")
                print(f"ddelbow_c: {arr_str(self.ddelbow_c)}")

                print(f"tau_J: {arr_str(self.tau_J)}")
                print(f"tau_J_d: {arr_str(self.tau_J_d)}")
                print(f"dtau_J: {arr_str(self.dtau_J)}")

                print(f"q: {arr_str(self.q)}")
                print(f"q_d: {arr_str(self.q_d)}")
                print(f"dq: {arr_str(self.dq)}")
                print(f"dq_d: {arr_str(self.dq_d)}")
                print(f"ddq_d: {arr_str(self.ddq_d)}")

                print(f"joint_contact: {arr_str(self.joint_contact)}")
                print(f"cartesian_contact: {arr_str(self.cartesian_contact)}")
                print(f"joint_collision: {arr_str(self.joint_collision)}")
                print(f"cartesian_collision: {arr_str(self.cartesian_collision)}")

                print(f"tau_ext_hat_filtered: {arr_str(self.tau_ext_hat_filtered)}")
                print(f"O_F_ext_hat_K: {arr_str(self.O_F_ext_hat_K)}")
                print(f"K_F_ext_hat_K: {arr_str(self.K_F_ext_hat_K)}")

                print(f"O_dP_EE_d: {arr_str(self.O_dP_EE_d)}")
                print(f"O_ddP_O: {arr_str(self.O_ddP_O)}")
                print(f"O_T_EE_c: {arr_str(self.O_T_EE_c)}")
                print(f"O_dP_EE_c: {arr_str(self.O_dP_EE_c)}")
                print(f"O_ddP_EE_c: {arr_str(self.O_ddP_EE_c)}")

                print(f"theta: {arr_str(self.theta)}")
                print(f"dtheta: {arr_str(self.dtheta)}")

                print(f"control_command_success_rate: {self.control_command_success_rate}")
                print(f"robotID: {self.robotID}")
                print(f"robot_mode: {self.robot_mode}")
