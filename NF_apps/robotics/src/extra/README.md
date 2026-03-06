The example use boost for the comunication between the master and slave

**Install boost**

```shell
sudo apt install libboost-all-dev
```

### Slave
The slave robot (the follower) is the UDP server, to Build the slave:
```shell
g++ -o franka_slave_server  franka_slave_server.cpp -lboost_system -lboost_thread -lpthread
```

Run:
```shell
./franka_slave_server 8889 127.0.0.1 127.0.0.1
```


### Master
The master (the Leader) is a UDP client, to build the master:
```shell
g++ -o franka_master_client franka_master_client.cpp -lboost_system -lboost_thread -lpthread
```

Run:
```shell
./franka_master_client 8889 127.0.0.1 127.0.0.1
```

