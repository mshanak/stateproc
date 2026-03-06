g++ -o franka_slave_server  franka_slave_server.cpp -lboost_system -lboost_thread -lpthread

g++ -o franka_master_client franka_master_client.cpp -lboost_system -lboost_thread -lpthread