import numpy as np
import socket
import time
import argparse
import os
from concurrent.futures import ThreadPoolExecutor, as_completed
from numba import njit, float64, int32
import struct

# Performance monitoring class
class PerformanceMonitor:
    def __init__(self):
        self.send_times = []
        self.processing_times = []
        self.sleep_times = []
        self.last_report_time = time.time()
        self.packets_since_last_report = 0

    def record_send(self, processing_time, sleep_time):
        self.send_times.append(time.time())
        self.processing_times.append(processing_time)
        self.sleep_times.append(sleep_time)
        self.packets_since_last_report += 1

    def get_stats(self):
        now = time.time()
        elapsed = now - self.last_report_time
        if elapsed > 0 and self.packets_since_last_report > 0:
            rate = self.packets_since_last_report / elapsed
            avg_proc = np.mean(self.processing_times[-self.packets_since_last_report:]) * 1000
            avg_sleep = np.mean(self.sleep_times[-self.packets_since_last_report:]) * 1000
            self.last_report_time = now
            self.packets_since_last_report = 0
            return {
                "rate": rate,
                "avg_processing_ms": avg_proc,
                "avg_sleep_ms": avg_sleep
            }
        return None

# Minimal RobotState for better performance
class RobotState:
    def __init__(self, minimal=True):
        if minimal:
            # Only initialize fields that will actually be updated
            self.O_T_EE = np.zeros((16,), dtype=np.float64)
            self.O_T_EE_d = np.zeros((16,), dtype=np.float64)
            self.O_dP_EE_d = np.zeros((6,), dtype=np.float64)
            self.K_F_ext_hat_K = np.zeros((6,), dtype=np.float64)
            self.robotID = 0
        else:
            # Full initialization (original code)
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

    def update_from_arrays(self, pos, vel, F, rID):
        """Update state from NumPy arrays directly."""
        # Update transformation matrix (O_T_EE)
        self.O_T_EE[12] = pos[0]
        self.O_T_EE[13] = pos[1]
        self.O_T_EE[14] = pos[2]

        # Similar mapping for the desired end-effector state
        self.O_T_EE_d[12] = pos[0]
        self.O_T_EE_d[13] = pos[1]
        self.O_T_EE_d[14] = pos[2]

        # Update velocity (dP_EE)
        self.O_dP_EE_d[0] = vel[0]
        self.O_dP_EE_d[1] = vel[1]
        self.O_dP_EE_d[2] = vel[2]

        # Update estimated external wrench (K_F_ext_hat_K)
        self.K_F_ext_hat_K[0] = F[0]
        self.K_F_ext_hat_K[1] = F[1]
        self.K_F_ext_hat_K[2] = F[2]

        self.robotID = rID

    def to_bytes_minimal(self):
        """Optimized version that only serializes the minimal set of fields."""
        format_string = (
            '<'    # Little-endian
            '16d'  # O_T_EE
            '16d'  # O_T_EE_d
            '6d'   # O_dP_EE_d
            '6d'   # K_F_ext_hat_K
            'i'    # robotID
        )

        values = (
            *self.O_T_EE.flat,
            *self.O_T_EE_d.flat,
            *self.O_dP_EE_d.flat,
            *self.K_F_ext_hat_K.flat,
            self.robotID,
        )

        return struct.pack(format_string, *values)

    def to_bytes(self):
        """Original full serialization method."""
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

        return struct.pack(format_string, *values)

# Numba optimized helper functions
@njit
def get_dataset_order(dataset_mode):
    """Returns the dataset folder order based on the dataset_mode."""
    dataset_folders_ordered = np.array([3, 17, 20, 6, 13, 18, 1, 2, 4, 5, 7, 8, 9, 10, 11, 12, 14, 15, 16, 19, 21])

    if dataset_mode == 1:
        return np.array([3, 17, 20, 6, 13, 18])  # Simple shapes
    elif dataset_mode == 2:
        return np.array([3, 1, 17, 2, 20, 5, 6, 8, 13, 10, 18, 19])  # Medium complexity
    elif dataset_mode == 3:
        return np.array([1, 2, 4, 5, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 18, 19, 21])  # Complex only
    elif dataset_mode == 4 or dataset_mode == 5:
        return np.array([1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21])  # Original order
    elif dataset_mode == 6:
        np.random.shuffle(dataset_folders_ordered)
        return dataset_folders_ordered  # Random order
    return dataset_folders_ordered

@njit
def update_robot_state(pos, vel, F, index):
    """Updates robot state using NumPy arrays and returns the updated values."""
    current_pos = np.zeros(3, dtype=float64)
    current_vel = np.zeros(3, dtype=float64)
    current_F = np.zeros(3, dtype=float64)

    current_pos = pos[:, index]
    current_vel = vel[:, index]
    current_F = F[:, index]

    return current_pos, current_vel, current_F

@njit
def prepare_batch_data(data, current_sample_index, valid_robots, robot_indices, group_indices, robot_indices_in_group):
    """Prepares batch data for multiple robots."""
    batch_pos = np.zeros((len(valid_robots), 3), dtype=float64)
    batch_vel = np.zeros((len(valid_robots), 3), dtype=float64)
    batch_F = np.zeros((len(valid_robots), 3), dtype=float64)
    batch_ids = np.zeros(len(valid_robots), dtype=int32)

    for i, valid in enumerate(valid_robots):
        r_index = robot_indices[valid]
        group_id = group_indices[valid]
        rr = robot_indices_in_group[valid]

        pos = data[group_id][rr]['pos']
        vel = data[group_id][rr]['vel']
        F = data[group_id][rr]['F']

        current_pos, current_vel, current_F = update_robot_state(pos, vel, F, current_sample_index)

        batch_pos[i] = current_pos
        batch_vel[i] = current_vel
        batch_F[i] = current_F
        batch_ids[i] = r_index

    return batch_pos, batch_vel, batch_F, batch_ids

def create_socket_pool(pool_size=10):
    """Create a smaller pool of sockets to be shared."""
    return [socket.socket(socket.AF_INET, socket.SOCK_DGRAM) for _ in range(pool_size)]

def send_as_udp_pooled(data_bytes, socket_pool, robot_id, ip, port):
    """Send using a socket from the pool based on robot_id."""
    sock_index = robot_id % len(socket_pool)
    try:
        socket_pool[sock_index].sendto(data_bytes, (ip, port))
        return True
    except Exception as e:
        print(f"Error sending packet: {e}")
        return False


def send_as_udp2(data_bytes, sock, ip, port):
    """Send the data as a UDP packet."""
    try:
        sock.sendto(data_bytes, (ip, port))
        return True
    except Exception as e:
        print(f"Error sending packet: {e}")
        return False

# def send_batch(batch_data, sockets, ip, port):
#     """Send a batch of data packets."""
#     results = []
#     for r_index, data_bytes in batch_data:
#         result = send_as_udp_pooled(data_bytes, sockets,r_index, ip, port)
#         results.append(result)
#     return results

def process_robot_chunk(robot_states, data, current_sample_index, chunk_robots, robots_per_group, minimal=True):
    """Process a chunk of robots in parallel."""
    results = []

    for r_index in chunk_robots:
        group_id = r_index // robots_per_group
        rr = r_index % robots_per_group

        if group_id < len(data) and rr < len(data[group_id]) and data[group_id][rr]['pos'].shape[1] > current_sample_index:
            pos = data[group_id][rr]['pos']
            vel = data[group_id][rr]['vel']
            F = data[group_id][rr]['F']

            current_pos, current_vel, current_F = update_robot_state(pos, vel, F, current_sample_index)

            robot_states[r_index].update_from_arrays(current_pos, current_vel, current_F, r_index)
            if minimal:
                robot_bytes = robot_states[r_index].to_bytes_minimal()
            else:
                robot_bytes = robot_states[r_index].to_bytes()

            results.append((r_index, robot_bytes))

    return results

def adaptive_sleep(target_duration, processing_time):
    """Adaptively adjust sleep time to maintain consistent timing."""
    sleep_time = max(0, target_duration - processing_time)
    if sleep_time > 0:
        time.sleep(sleep_time)
    return sleep_time

def load_and_prepare_data(symbol_folders, number_of_groups):
    """Load dataset files and prepare them for processing."""
    data = []
    total_samples = 0
    max_samples_per_file = 0

    print(f"Loading data from {number_of_groups} groups")

    for group_id in range(number_of_groups):
        assigned_folder = symbol_folders[group_id % len(symbol_folders)]
        dataset_path = f"{assigned_folder}/symbol_data_smooth.npy"

        try:
            symbol_data = np.load(dataset_path, allow_pickle=True)
            data.append(symbol_data)

            for entry in symbol_data:
                samples = entry['pos'].shape[1]
                total_samples += samples
                max_samples_per_file = max(max_samples_per_file, samples)

            print(f"Loaded: {dataset_path}, Samples: {symbol_data[0]['pos'].shape[1]}")
        except Exception as e:
            print(f"Error loading {dataset_path}: {e}")
            # Add empty placeholder to maintain indexing
            data.append([])

    print(f"Total samples: {total_samples}, Max samples per file: {max_samples_per_file}")
    return data, total_samples, max_samples_per_file

def calculate_robot_mappings(number_of_robots, robots_per_group):
    """Pre-calculate robot to group mappings."""
    robot_indices = np.arange(number_of_robots)
    group_indices = robot_indices // robots_per_group
    robot_indices_in_group = robot_indices % robots_per_group

    return robot_indices, group_indices, robot_indices_in_group

def main(ip, port, exp_id, dataset_mode, use_minimal=True, chunk_size=16):
    """Main function to send robot state data via UDP."""
    # Set up experiment parameters
    exp_id_to_robot_count = {
        i: count for i, count in zip(range(1, 33), [1, 10, 100, 500] * 8)
    }
    number_of_robots = exp_id_to_robot_count.get(exp_id, 1)
    print(f"Number of robots: {number_of_robots}")

    # Configure dataset
    dataset_folders_ordered = get_dataset_order(dataset_mode)
    symbol_folders = [f'./client_scripts/dataset/{str(i).zfill(2)}' for i in dataset_folders_ordered]
    print(f"Dataset mode: {dataset_mode}, Folders: {dataset_folders_ordered}")

    # Constants
    SAMPLING_RATE = 1e-3  # 1000Hz
    robots_per_group = 6
    number_of_groups = (number_of_robots + robots_per_group - 1) // robots_per_group

    # Initialize performance monitoring
    monitor = PerformanceMonitor()

    # Pre-calculate robot mappings
    robot_indices, group_indices, robot_indices_in_group = calculate_robot_mappings(number_of_robots, robots_per_group)

    # Create robot state objects and UDP sockets (reuse these objects)
    robot_states = [RobotState(minimal=use_minimal) for _ in range(number_of_robots)]
    sockets = create_socket_pool(10) # [socket.socket(socket.AF_INET, socket.SOCK_DGRAM) for _ in range(number_of_robots)]

    # Set socket options for better performance
    for sock in sockets:
        sock.setsockopt(socket.SOL_SOCKET, socket.SO_SNDBUF, 262144)  # Larger send buffer

    # Load dataset
    data, total_samples, max_samples_per_file = load_and_prepare_data(symbol_folders, number_of_groups)

    # Initialize counters
    pkt_counter = 0
    current_sample_index = 0
    counter_seconds = -1

    # Prepare processing chunks
    num_chunks = max(1, number_of_robots // chunk_size)
    chunks = np.array_split(range(number_of_robots), num_chunks)

    # Maximum number of samples to process
    max_sample_index = max_samples_per_file

    # Main processing loop
    with ThreadPoolExecutor(max_workers=os.cpu_count()) as processor:
        while current_sample_index < max_sample_index:
            loop_start_time = time.time()

            # Submit tasks for each chunk of robots
            future_results = [
                processor.submit(
                    process_robot_chunk,
                    robot_states,
                    data,
                    current_sample_index,
                    chunk,
                    robots_per_group,
                    use_minimal
                )
                for chunk in chunks
            ]

            # Process results as they complete
            for future in as_completed(future_results):
                try:
                    results = future.result()
                    for r_index, robot_bytes in results:
                        send_as_udp_pooled(robot_bytes, sockets,r_index, ip, port)
                        # send_as_udp(robot_bytes, sockets[r_index], ip, port)
                        pkt_counter += 1
                except Exception as e:
                    print(f"Error processing robot chunk: {e}")

            # Increment sample index
            current_sample_index += 1

            # Calculate processing time and sleep accordingly
            loop_end_time = time.time()
            processing_time = loop_end_time - loop_start_time
            sleep_time = adaptive_sleep(SAMPLING_RATE, processing_time)

            # Record performance metrics
            monitor.record_send(processing_time, sleep_time)

            # Report statistics periodically
            if int(time.time()) > counter_seconds:
                counter_seconds = int(time.time())
                stats = monitor.get_stats()
                if stats:
                    print(f"Time: {counter_seconds}s, Packets: {pkt_counter}, "
                          f"Rate: {stats['rate']:.1f} pkt/s, "
                          f"Processing: {stats['avg_processing_ms']:.3f}ms, "
                          f"Sleep: {stats['avg_sleep_ms']:.3f}ms")
                else:
                    print(f"Time: {counter_seconds}s, Packets: {pkt_counter}")

    # Clean up
    for sock in sockets:
        sock.close()

    print(f"Transmission complete. Sent {pkt_counter} packets.")

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Send robot data via UDP.")
    parser.add_argument("--ip", type=str, default="127.0.0.1", help="Destination IP")
    parser.add_argument("--port", type=int, default=5005, help="Destination port")
    parser.add_argument("--exp_id", type=int, default=1, help="Experiment ID")
    parser.add_argument("--dataset-mode", type=int, default=0, help="Dataset mode")
    parser.add_argument("--use-minimal", action="store_true", help="Use minimal serialization")
    parser.add_argument("--chunk-size", type=int, default=16, help="Number of robots per processing chunk")

    args = parser.parse_args()
    print(f"\nSending traffic to: {args.ip}:{args.port}")
    main(args.ip, args.port, args.exp_id, args.dataset_mode, args.use_minimal, args.chunk_size)
