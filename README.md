# StateProc Framework
StateProc extends stateful Network Functions (NFs) with with enhanced processing capabilities in Mobile Edge Clouds (MECs). StateProc empower NFs with runtime custom processing capabilities while preserving low-latency operation. It introduces controller that coordinates custom processing across distributed NFs and a lightweight shared library embedded in each NF to execute custom processing functions with minimal code changes.

### Development Requirements:
It is recomended to use Ubuntu during the development.

#### Controller
The Controller is built using java 1.8,
java version 1.8
```shell
sudo apt-get install openjdk-8-jdk
```

 ```shell
java -jar ./apps/SDMBNapps.jar -cf   ./apps/controller_configs/5.prop
 ```


**OpenNF setup:** you should have a folder called `floodlight-0.90`, the follow the tutorial in the `OpenNF-setup.md` file


#### Client (Shared lib)
gcc-9 is needed ( newer versoin will give error in prads), you can check how to use gcc-9 as default compiler here: https://linuxconfig.org/how-to-switch-between-multiple-gcc-and-g-compiler-versions-on-ubuntu-22-04-lts-jammy-jellyfish

sudo apt-get install libpcap-dev

```
sudo apt-get install libjsoncpp-dev
```
We need to re-name the json-c library to json:
```cd /usr/include```
```
sudo mv json-c/ json
```

## How to run the experiments:
```
sudo -E bash statproc_run.sh
```

Dont forgit the ```-E``` parameter




## Docker Build
This project support deploying the controller and the NF as a Docker containers, currently the following components of the project are ready to be used in containerized envorinment:
1. Controller
2. NF_apps
  - robotics
  - autonomous-driving-app

### 1. Build the controller Docker image:
```shell
docker build -f apps/Dockerfile --progress=plain -t stateproc/controller .
```
To run a temporary controller container, the container take an ENV vraible `CONFIG_FILE` that specify which `.prop` file to load:
```shell
docker run --rm -e CONFIG_FILE=12_PROC_testRobotics.prop --name stateproc-controller stateproc/controller
```
Stop the controller and delete automatically:
```shell
docker stop stateproc-controller
```

### 2. Build the NF docker images
Each NF folder contains a README file that explain how to build the docker images
