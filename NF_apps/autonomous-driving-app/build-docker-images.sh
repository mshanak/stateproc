
#build the shared_library as a base image
#Folder: distributed_shared/
#docker build -t stateproc/base .

docker build -f ServerDockerfile -t stateproc/cars-server .
docker build -f ClientDockerfile -t stateproc/cars-client .
