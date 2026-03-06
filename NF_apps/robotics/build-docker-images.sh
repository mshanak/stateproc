
#build the shared_library as a base image
#Folder: distributed_shared/
#docker build -t stateproc/base .

docker build -f Dockerfile-leader -t stateproc/robotic-leader .
docker build -f Dockerfile-follower -t stateproc/robotic-follower .
docker build -f Dockerfile-client -t stateproc/robotic-client .