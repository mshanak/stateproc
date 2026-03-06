# Robotics App
We will deploy the [franka telemanipulation](https://github.com/arsh09/franka_telemanipulation) as an NF, this network function is stateless by default, so we need to make it stateful, for example, we make it stateful in case the robot restarts or some error happens it should go back to its last state.

To generate the robot traffic, we can benefit from the following datasets to simulate the robot: [**dataset**](https://github.com/PaulPauls/franka_emika_panda_pybullet/tree/master/movement_datasets), [**dataset 2**](https://data.mendeley.com/datasets/ctw2256phb/2), [**dataset 3**](https://data.mendeley.com/datasets/35wb9ycrtz/1), [**dataset** 4](https://rh20t.github.io/), [dataset 5 ](https://github.com/AutoLabModena/Panda-Co-Manipulation-Dataset)(with publication)

**State:**

The example uses Robostate struct that comes from the robot, we can use it as a state: `(FLowInfo:PerflowKey, lastSentState:Robostate)`



**Custom processing:**

We can use deadbands (DB) or linear signal prediction as a custom processing.
The DB algorithm will use the NF state to make the decision (send /not send the robot state)

**What to measure?**

State transfer time
For custom processing, we can measure how many transmissions we saved



## Implementation
```

   Leader -------------- Follower
      ^
      |
      |
      |
   client.py

```

**Connections:**
1. Client TO Leader: We used a normal UDP socket listening on port 5005
2. Leader To Follower: we used the same code from the teleoperatoin repository, they used Boost library. The follower used as a boost server while the leader is the client

## Build the project:
**Prerequisites:**
   1. boost library

**Install boost**

```shell
sudo apt install libboost-all-dev
```

**Build the project:**
To compile the C++ code, run the following command:
```shell
bash ./build.sh
```
To clean the project befor building it (slower), run:
```shell
bash ./build.sh clean
```


## Testing
During the development, you can test the E2E workflow as follows:

**1. Run the Leader**
```shell
   # "Usage: ./leader  <server-port>  <server-pc-host> [<exp_id> <PROC_enabled_deadbands> <PROC_DB_threshold>]
   #  ./leader 8889 127.0.0.1
    ./leader 8889 127.0.0.1 6
    ./leader 8889 127.0.0.1 6 1 0.01 0 #enable deadbands for testing
    ./leader 8889 127.0.0.1 6 1 0.01 1 #enable adaptive deadbands for testing
```

**2. Run the Follower:**

It is important to run the follower befor the leader, we need to follower to be the src NF
```shell
   #Usage: follower  <server-port> <expirement_id> <PROC_enabled_linear_prediction>
    ./follower 8889 6
    ./follower 8889 6 1 #enable prediction
    ./follower 8889 6 1 1 #enable prediction & feedback
    ./follower 8889 6 1 1 5 #enable prediction & feedback && PROC_linear_prediction_feedback_ratio=5
    
```

**3. Run the traffic generator (client.py)**
```shell
python3 client_scripts/client.py --port 5005 --ip 127.0.0.1 --exp_id 4
```


## Run the experiment with the controler in Mininet


1. start the controller
 ```shell
    stateproc$ java -jar ./apps/SDMBNapps.jar -cf   ./apps/controller_configs/5.prop
 ```

2. start the mininet topolgy
 ```shell
    sudo -E python3 tutorial_topo.py
 ```
After running everything, we can start the experiment:

- h1 (traffic generator):
 ```shell
   bash ./client_scripts/start.sh
   # python3 client_scripts/client.py --port 5005 --ip 10.11.0.2
 ```

- h2:
 ```shell
   # "Usage: ./leader  <server-port>  <server-pc-host> [<exp_id> <PROC_enabled_deadbands> <PROC_DB_threshold>]
   #  ./leader 8889 127.0.0.1
   ./leader 8889 10.11.0.3 6
   ./leader 8889 10.11.0.3 6 1 0.01 0 #enable deadbands for testing
   ./leader 8889 10.11.0.3 6 1 0.01 1 #enable adaptive deadbands for testing
 ```

- h3:
 ```shell
      #Usage: follower  <server-port> <expirement_id> <PROC_enabled_linear_prediction>
    ./follower 8889 6
    ./follower 8889 6 1 #enable prediction
    ./follower 8889 6 1 1 #enable prediction & feedback
    ./follower 8889 6 1 1 5 #enable prediction & feedback && PROC_linear_prediction_feedback_ratio=5
 ```




## Build the Docker images
Prerequest: To build the docker images for this proect, make sure that the `stateproc/base:latest` is alresdy built. To build the `stateproc/base` follow the instrution in the `distributed_shared/README.md`


build the images
```shell
bash build-docker-images.sh
```

Create a custom network for stateproc containers:
```shell
docker network create --subnet=173.17.0.0/24  stateproc_network
```

RUN the controller
```shell
docker run --rm -e CONFIG_FILE=12_PROC_testRobotics.prop --name stateproc-controller stateproc/controller
```

Run the Follower container:
```shell
docker run --rm --net stateproc_network --ip 173.17.0.50 --name stateproc-follower stateproc/robotic-follower
```
Run the Leader container:
```shell
docker run --rm -e SERVER_IP=173.17.0.50 --net stateproc_network --ip 173.17.0.51 --name stateproc-leader stateproc/robotic-leader
```
Note: the SERVER_IP is the IP of the Follower container

Run the client python script:
```shell
# python3 client_scripts/client.py --ip 173.17.0.51
docker run --rm stateproc/robotic-client
```

Stop the containers:
```shell
docker stop stateproc-leader stateproc-follower

```
