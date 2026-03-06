#include <uWS/uWS.h>
#include <iostream>
#include <fstream>
#include "json.hpp"
#include <unistd.h>
//#include <thread>
#include <pthread.h>

using std::string;
using std::fstream;

struct ThreadArgs {
    uWS::WebSocket<uWS::CLIENT> ws_client;
};

void* traffic_gen(void* arg){
    struct ThreadArgs* args = (struct ThreadArgs*)arg;
    uWS::WebSocket<uWS::CLIENT> ws_client = args->ws_client;
    string data_file = "data.txt";
    fstream rdata (data_file);
    string line;
    string sdata;
    if (rdata.is_open()){
        while (getline (rdata, line)){
            std::cout << line << '\n';
            sdata = "42" + line;
            ws_client.send(sdata.data(), sdata.length(), uWS::OpCode::TEXT);
            sleep(1);
            //break;
        }
    }
    rdata.close();
}

int main()
{
//    uWS::Hub h_recv;
    uWS::Hub h;

    h.onConnection([&h](uWS::WebSocket<uWS::CLIENT> ws, uWS::HttpRequest req) {
        char message[] = "hello";
        std::cout << "Client send: " << message << std::endl;
        struct ThreadArgs threadArgs;
        threadArgs.ws_client = ws;
        pthread_t thread_traffic_gen;
        pthread_create(&thread_traffic_gen, NULL, traffic_gen, &threadArgs);
        pthread_join(thread_traffic_gen, NULL);
    });


    h.onMessage([&h]
                        (uWS::WebSocket<uWS::CLIENT> ws, char *data, size_t length,
                         uWS::OpCode opCode) {
        std::cout << "Data received from server:" <<  data << std::endl;

    });

    h.onDisconnection([&h](uWS::WebSocket<uWS::CLIENT> ws, int code,
                           char *message, size_t length) {
        ws.close();
        std::cout << "Disconnected" << std::endl;
    });

    std::cout << "Connection started." << std::endl;
    h.connect("ws://127.0.0.1:4567", nullptr);
    h.run();

    std::cout << "Connection terminated." << std::endl;

    return 0;
}




