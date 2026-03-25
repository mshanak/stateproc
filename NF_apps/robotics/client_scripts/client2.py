import numpy as np
import socket
import struct
import time
import argparse
from concurrent.futures import ThreadPoolExecutor
from robot_state import RobotState
from math import prod
import random

def send_as_udp(data_bytes, sock, ip, port):
    # Send the data as a UDP packet
    sock.sendto(data_bytes, (ip, port))

number_of_robots=1

# dataset_mode: 0:normal. 1: simple shapes only, 2: medium, 3: complex only

def main(ip, port, exp_id, dataset_mode):
    exp_id_to_robot_count = {
        1: 1, 2: 10, 3: 100, 4: 500,
        5: 1, 6: 10, 7: 100, 8: 500,
        9: 1, 10: 10, 11: 100, 12: 500,
        13: 1, 14: 10, 15: 100, 16: 500,

        17: 1, 18: 10, 19: 100, 20: 500,
        21: 1, 22: 10, 23: 100, 24: 500,
        25: 1, 26: 10, 27: 100, 28: 500,
        29: 1, 30: 10, 31: 100, 32: 500
    }
    if exp_id>0:
        number_of_robots=exp_id_to_robot_count[exp_id]
        print("number of robots",number_of_robots)
    # List of available symbol folders
    datset_folders_ordered=[3,17,20,6,13,18,1,2,4,5,7,8,9,10,11,12,14,15,16,19,21]

    if dataset_mode==1:
        # 1: simple shapes only
        datset_folders_ordered=[5,3,17,20,6,13,18,]
    elif dataset_mode==2:
        # 2: medium
        datset_folders_ordered=[3,1,17,2,20,8,13,10,18,19]
    elif dataset_mode==3:
        # 3: complex only
        datset_folders_ordered=[1,2,4,5,7,8,9,10,11,12,13,14,15,16,18,19,21]
    elif dataset_mode==4:
        # 4: original order
        datset_folders_ordered=[1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21]
    elif dataset_mode==6:
        # 6: random
        datset_folders_ordered=[1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21]
        random.shuffle(datset_folders_ordered)

    print("dataset_mode",dataset_mode, "datset_folders_ordered:",datset_folders_ordered)
    symbol_folders = [f'./client_scripts/dataset/{str(i).zfill(2)}' for i in datset_folders_ordered]
    # samples: min=5626 , max= 26019 samples, mean: 15788
    # Create an instance of RobotState
    robot_state = RobotState()
    SAMPLING_RATE = 1e-3  # 1000Hz sampling rate
    period = 1 / SAMPLING_RATE
    counter_seconds = -1

    # Create sockets for each robot
    sockets = [socket.socket(socket.AF_INET, socket.SOCK_DGRAM) for _ in range(number_of_robots)]

    # Preallocate arrays for position, velocity, and force
    current_pos = np.zeros((3, 1))
    current_vel = np.zeros((3, 1))
    current_F = np.zeros((3, 1))

    # Group robots in sets of 6
    robots_per_group = 6

    # Calculate how many unique dataset groups we can have
    total_unique_groups = len(symbol_folders)
    total_unique_robot_slots = total_unique_groups * robots_per_group

    # Determine if robots exceed available unique dataset recordings
    if number_of_robots > total_unique_robot_slots:
        print(f"WARNING: Number of robots ({number_of_robots}) exceeds unique dataset slots "
              f"({total_unique_robot_slots}). Robots sharing the same recording will have "
              f"a random starting sample offset within [0, 19].")

    # Compute the actual number of groups needed (with wrapping)
    number_of_groups = (number_of_robots + robots_per_group - 1) // robots_per_group

    # Precompute a random starting offset for each robot
    # Robots that map to a unique (group, sub-index) for the first time get offset 0.
    # Robots that reuse an already-taken slot get a random offset in [0, 19].
    MAX_SHIFT = 20
    robot_start_offsets = [0] * number_of_robots
    seen_slots = {}  # key: (wrapped_group_id, rr), value: count of robots assigned

    for r_index in range(number_of_robots):
        robot_group_id = r_index // robots_per_group
        rr = r_index - (robot_group_id * robots_per_group)
        wrapped_group_id = robot_group_id % total_unique_groups

        slot_key = (wrapped_group_id, rr)
        if slot_key not in seen_slots:
            # First robot to use this slot — no offset
            seen_slots[slot_key] = 1
            robot_start_offsets[r_index] = 0
        else:
            # Duplicate robot on this slot — apply random shift
            seen_slots[slot_key] += 1
            robot_start_offsets[r_index] = random.randint(0, MAX_SHIFT - 1)

    print(f"Robot start offsets (first 50): {robot_start_offsets[:50]}")

    # Loop over all data in the dataset and send each triple via UDP
    pkt_counter=0
    with ThreadPoolExecutor(max_workers=number_of_robots) as executor:
        samples_count=0
        max_file_sympols=0
        data=[]

        # Load data only for the unique groups (no duplicates)
        unique_groups_needed = min(number_of_groups, total_unique_groups)
        for group_id in range(unique_groups_needed):
            assigned_symbol_folder = symbol_folders[group_id % len(symbol_folders)]
            selected_file = "symbol_data_smooth.npy"
            dataset_path = assigned_symbol_folder+"/"+ selected_file
            symbol_data = np.load(dataset_path, allow_pickle=True)

            data.append(symbol_data)
            for i in range(len(symbol_data)):
                samples_count+=symbol_data[i]['pos'].shape[1]
                if(symbol_data[i]['pos'].shape[1]>max_file_sympols):
                    max_file_sympols=symbol_data[i]['pos'].shape[1]
                print("file:",dataset_path ," size=",symbol_data[i]['pos'].shape[1])

        # Recalculate samples_count to account for all robots (including duplicates with offsets)
        # We need to figure out the actual total packets that will be sent
        total_samples_to_send = 0
        for r_index in range(number_of_robots):
            robot_group_id = r_index // robots_per_group
            rr = r_index - (robot_group_id * robots_per_group)
            wrapped_group_id = robot_group_id % total_unique_groups
            offset = robot_start_offsets[r_index]
            num_samples_for_robot = data[wrapped_group_id][rr]['pos'].shape[1] - offset
            if num_samples_for_robot > 0:
                total_samples_to_send += num_samples_for_robot

        samples_count = total_samples_to_send
        print("samples_count: ",samples_count, ", Estimated transmission duration: ",max_file_sympols/1000," sec")

        current_sample_index=0
        while pkt_counter < samples_count:
            loop_start_time = time.time()
            for r_index in range(number_of_robots):
                robot_group_id = r_index // robots_per_group
                rr = r_index - (robot_group_id * robots_per_group)
                # Wrap the group ID so duplicate robots reuse the same data
                wrapped_group_id = robot_group_id % total_unique_groups

                # Apply the per-robot starting offset
                offset = robot_start_offsets[r_index]
                actual_sample_index = current_sample_index + offset

                if data[wrapped_group_id][rr]['pos'].shape[1] > actual_sample_index:
                    pos = data[wrapped_group_id][rr]['pos']
                    vel = data[wrapped_group_id][rr]['vel']
                    F = data[wrapped_group_id][rr]['F']

                    current_pos[0] = pos[0, actual_sample_index]
                    current_pos[1] = pos[1, actual_sample_index]
                    current_pos[2] = pos[2, actual_sample_index]
                    current_vel[0] = vel[0, actual_sample_index]
                    current_vel[1] = vel[1, actual_sample_index]
                    current_vel[2] = vel[2, actual_sample_index]
                    current_F[0] = F[0, actual_sample_index]
                    current_F[1] = F[1, actual_sample_index]
                    current_F[2] = F[2, actual_sample_index]

                    robot_state.update_from_dataset(current_pos, current_vel, current_F, r_index)
                    robot_bytes = robot_state.to_bytes()
                    if pkt_counter==1:
                        robot_state.print_state()
                    executor.submit(send_as_udp, robot_bytes, sockets[r_index], ip, port)
                    pkt_counter+=1
            current_sample_index+=1

            # Calculate the elapsed time for processing
            loop_end_time = time.time()
            processing_time = loop_end_time - loop_start_time
            sleep_time = max(0, SAMPLING_RATE - processing_time)

            # Print every one second
            if int(time.time()) > counter_seconds:
                counter_seconds = int(time.time())
                print("Passed time in simulation: {:>4} sec".format(counter_seconds), " Sent packets : {:>4} ".format(pkt_counter))

            time.sleep(sleep_time)

    # Close the sockets
    for sock in sockets:
        sock.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description='Send a message to a destination IP and port via UDP.')
    parser.add_argument('--ip', type=str, default='127.0.0.1', help='Destination IP address (default: 127.0.0.1)')
    parser.add_argument('--port', type=int, default=5005, help='Destination port number')
    parser.add_argument('--exp_id', type=int, default=1, help='Experiment ID (default: 1)')
    parser.add_argument('--dataset-mode', type=int, default=0, help='Dataset complexity (default: 0 normal)')

    args = parser.parse_args()
    print("\nSending traffic to:", args.ip, ":", args.port)
    main(args.ip, args.port,args.exp_id,args.dataset_mode)
