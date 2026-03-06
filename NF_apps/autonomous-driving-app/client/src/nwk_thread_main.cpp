#include <uWS/uWS.h>
#include <iostream>
#include <fstream>
#include "json.hpp"
#include <unistd.h>
#include <thread>

using std::string;
using std::fstream;


uWS::Hub h;

void* send_traffic(void* arg){
//    struct ThreadArgs* args = (struct ThreadArgs*)arg;
//    int id = args->id;
    h.onConnection([&h](uWS::WebSocket<uWS::CLIENT> ws, uWS::HttpRequest req) {
        char message[] = "hello";
        std::cout << "Client send: " << message << std::endl;
        string data_file = "data.txt";
        fstream rdata (data_file);
        string line;
        string sdata;
        if (rdata.is_open()){
            while (getline (rdata, line)){
                std::cout << line << '\n';
                sdata = "42" + line;
                ws.send(sdata.data(), sdata.length(), uWS::OpCode::TEXT);
                sleep(1);
            }
        }
        rdata.close();
    });
}

void* receive_traffic(void* arg){
//    struct ThreadArgs* args = (struct ThreadArgs*)arg;
//    int id = args->id;
     std::cout << "Checking data received." << std::endl;
    h.onMessage([&h]
                        (uWS::WebSocket<uWS::CLIENT> ws, char *data, size_t length,
                         uWS::OpCode opCode) {
        std::cout << "Data received from server:" <<  data << std::endl;

    });
}


int main()
{
//    uWS::Hub h_recv;
//    uWS::Hub h;
//    struct ThreadArgs threadArgs;
//    int id = 1;
//    threadArgs.id = id;
    pthread_t thread_send_traffic, thread_recv_traffic;
    pthread_create(&thread_send_traffic, NULL, send_traffic, NULL);
    pthread_create(&thread_recv_traffic, NULL, receive_traffic, NULL);
    pthread_join(thread_send_traffic, NULL);
    pthread_join(thread_recv_traffic, NULL);
    
    h.onDisconnection([&h](uWS::WebSocket<uWS::CLIENT> ws, int code,
                           char *message, size_t length) {
        ws.close();
        std::cout << "Disconnected" << std::endl;
    });

    std::cout << "Connection started." << std::endl;

    h.connect("ws://192.168.0.8:4567", nullptr);
    h.run();

    std::cout << "Connection terminated." << std::endl;

    return 0;
}

