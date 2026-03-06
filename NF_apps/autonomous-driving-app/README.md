# autonomous driving app
Self-Driving Car Engineer Nanodegree Program.
This project provided by Tung, It has a controlling app (server) and a client app.



## Getting started
To build the project, refer the README file inside the `controlling-app`,


## Build the project
The project has two parts, you need to build them as follow:
1. The controlling-app:
```shell
mkdir build && cd build
cmake .. && make
```


3. Compile: ``
4. Run it: `./path_planning`.



## Run tha simulation
After building the controlling app and the client app,
- To run the controlling app, inside `controlling-app/build/` folder run the compiled app `./path_planning`.
- To run the client app which simulat a car, inside the `client/build/` folder, run `./car_client`.




## How to run during development
**Control app:**
```shell
controlling-app/build$ ./path_planning
```

**Client App:**
```shell
#Usage: ./car_client  <server-ip>  <server-port> <data-file-path> <cars-count>
client/build$ ./car_client 127.0.0.1 4567 data.txt 3
```


## How to run in Mininet
**1. Run the mininet topology**
```shell
sudo python3 tutorial_topo.py
```

**2. Control app:**
We need to run two instances of the controll app on `h2` and `h3` by runing the following command in each host xterm:
```shell
controlling-app/build$ ./path_planning 4567 35
```

**3. Client App:**
In `h1` xterm, run the client app to start sending car values:
```shell
#Usage: ./car_client  <server-ip>  <server-port> <data-file-path> <exp-id>
client/build$ ./car_client 10.11.0.2 4567 data.txt 35
```

# Build docker image
###  Build the controlling-app
```shell
docker build -f ServerDockerfile -t stateproc/cars-server .
```
To run a container:
```shell
docker run --rm --name cars-controller stateproc/cars-server
```

### Build the client app
```shell
docker build -f ClientDockerfile -t stateproc/cars-client .
```
To run a container:
```shell
docker run --rm --name cars-client stateproc/cars-client
```
