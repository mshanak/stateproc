#include <iostream>
#include <string>
#include <fstream>
#include <unordered_map>
#include <chrono>
#include <thread>
#include <cstring>    // for bzero
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>   // for close()
#include "json.hpp"   // Assuming you still need JSON
#include <fcntl.h> // Add this line
// If you previously used "json.hpp" from the same folder, ensure it’s included.

using std::fstream;
using std::string;

std::string server_ip = "127.0.0.1"; // Default IP
int server_port = 4567;              // Default port
string data_file = "data.txt";
int cars_count = 1;
int exp_id = 20;
int message_per_seconds=5; //how many car data ise sent per second

int main(int argc, char *argv[])
{
    srand(time(0));
    if (argc != 5)
    {
        std::cerr << "Usage: " << argv[0] << " <server-ip> <server-port> <data-file-path> <EXPERIMENT_ID: (20-25) >\n";
        // Not returning intentionally, to allow defaults.
    }

    if (argc > 1) {
        server_ip = argv[1];
    }
    if (argc > 2) {
        server_port = std::stoi(argv[2]);
    }
    if (argc > 3) {
        data_file = argv[3];
    }
    if (argc > 4) {
        std::unordered_map<int, int> exp_id_to_robot_count = {
            {50, 1}, {51, 10}, {52, 100}, {53, 500},
            {54, 1}, {55, 10}, {56, 100}, {57, 500},
            {58, 1}, {59, 10}, {60, 100}, {61, 500},
            {62, 1}, {63, 10}, {64, 100}, {65, 500},
            {66, 1}, {67, 10}, {68, 100}, {69, 500},
            {70, 1}, {71, 10}, {72, 100}, {73, 500},
            {74, 1}, {75, 10}, {76, 100}, {77, 500},
            {78, 1}, {79, 10}, {80, 100}, {81, 500},
            {82, 1}, {83, 10}, {84, 100}, {85, 500},
            {86, 1}, {87, 10}, {88, 100}, {89, 500},
            {90, 1}, {91, 10}, {92, 100}, {93, 500},
            {94, 1}, {95, 10}, {96, 100}, {97, 500}
        };
        exp_id = std::stoi(argv[4]);
        cars_count = exp_id_to_robot_count[exp_id];
    }
    if (argc > 5) {
        message_per_seconds = std::stoi(argv[5]);
    }
    std::cout << "Server: " << server_ip
              << " ,Port: " << server_port
              << " ,EXPERIMENT_ID: " << exp_id
              << " ,Data File: " << data_file
              << " ,Cars Count: " << cars_count
              << " ,Message/Second: "<< message_per_seconds
              << std::endl;

    // Create a UDP socket
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        std::cerr << "Error: cannot create socket\n";
        return 1;
    }

    // Set server address
    sockaddr_in server_addr;
    bzero(&server_addr, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(server_port);
    if (inet_pton(AF_INET, server_ip.c_str(), &server_addr.sin_addr) <= 0) {
        std::cerr << "Invalid address/ Address not supported\n";
        close(sockfd);
        return 1;
    }

    // Open the data file
    fstream rdata(data_file);
    if (!rdata.is_open()) {
        std::cerr << "Unable to open data file: " << data_file << "\n";
        close(sockfd);
        return 1;
    }

    std::cout << "Connection started (UDP send/receive)." << std::endl;

    int pkt_count = 0;
    string line;
    int while_sleep_interval=1000/message_per_seconds;
    // Make socket non-blocking for recvfrom so we can poll for responses
    int flags = fcntl(sockfd, F_GETFL, 0);
    fcntl(sockfd, F_SETFL, flags | O_NONBLOCK);

    while (std::getline(rdata, line)) {
        auto start_time = std::chrono::steady_clock::now();
        for (int car_id = 0; car_id < cars_count; car_id++) {
            // The original code modifies the line by removing last two chars and
            // adding car_id. Ensure line always ends with "}]".
            // Example: If line ends with "}]",
            // we remove ']' and '}' and then add `, "car_id": X}]`
            // Adjust this logic based on your actual data file format.
            if (line.size() >= 2) {
                // Remove last two chars '}]'
                line.pop_back(); // remove '}'
                line.pop_back(); // remove ']'
                // Now add `, "car_id": car_id}]`
                line += ", \"car_id\": " + std::to_string(car_id) + "}]";
            }

            // Send data to server
            ssize_t sent = sendto(sockfd, line.data(), line.size(), 0, (struct sockaddr *)&server_addr, sizeof(server_addr));
            if (sent < 0) {
                std::cerr << "sendto error\n";
            } else {
                pkt_count++;
            }

            // Attempt to receive a response from the server (non-blocking)
            char buffer[65536];
            sockaddr_in from_addr;
            socklen_t from_len = sizeof(from_addr);
            ssize_t recv_len = recvfrom(sockfd, buffer, sizeof(buffer)-1, 0, (struct sockaddr *)&from_addr, &from_len);
            if (recv_len > 0) {
                buffer[recv_len] = '\0';
                // std::string response_str(buffer);
                // Print response from server (if needed)
                // std::cout << "Data received from server: " << response_str << std::endl;
            }

            if (pkt_count % 10 == 0) {
                std::cout << "[Packets Statistics] Packets Sent: " << pkt_count << std::endl;
            }
            int randomNumber = (rand() % 3) + 1;
            std::this_thread::sleep_for(std::chrono::microseconds(1));
        }

        // If you want to slow down sending further:
        auto end_time = std::chrono::steady_clock::now();
        auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count();

        // Sleep only if we haven't already exceeded 200 ms
        if (elapsed_ms < while_sleep_interval) {
            std::this_thread::sleep_for(std::chrono::milliseconds(while_sleep_interval - elapsed_ms));
        }
    }

    rdata.close();

    // Optionally, after sending all packets, we could wait a bit for last responses:
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    // Attempt final reads:
    {
        char buffer[65536];
        sockaddr_in from_addr;
        socklen_t from_len = sizeof(from_addr);
        ssize_t recv_len;
        while ((recv_len = recvfrom(sockfd, buffer, sizeof(buffer)-1, 0, (struct sockaddr *)&from_addr, &from_len)) > 0) {
            buffer[recv_len] = '\0';
            std::string response_str(buffer);
            // std::cout << "Final response from server: " << response_str << std::endl;
        }
    }

    close(sockfd);
    std::cout << "Connection terminated." << std::endl;

    return 0;
}
