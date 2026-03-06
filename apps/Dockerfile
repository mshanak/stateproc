# Stage 1: Build
FROM openjdk:8-jdk AS build

# Install Ant
RUN apt-get update && apt-get install -y ant

# Set the working directory
WORKDIR /app

# Copy the build.xml file and source code to the container
COPY ./controller ./controller
COPY ./floodlight-0.90 ./floodlight-0.90
COPY ./apps ./apps

RUN ls -la

#Build floodlight project
WORKDIR /app/floodlight-0.90
RUN ant clean
RUN ant

#Build controller project
RUN cp target/floodlight.jar /app/controller/lib/floodlight.jar
WORKDIR /app/controller
RUN ant clean
RUN ant

#Build apps project
WORKDIR /app/apps
RUN ant clean
RUN ant

# Stage 2: Runtime
FROM openjdk:8-jre

ENV CONFIG_FILE=12_PROC_testRobotics.prop


# Set the working directory
WORKDIR /app

# Copy the built JAR file from the build stage
COPY --from=build /app/apps/SDMBNapps.jar .
COPY --from=build /app/apps/*.prop .
RUN ls -la

# Set the entry point to run the JAR file
CMD ["sh", "-c","java -jar SDMBNapps.jar -cf $CONFIG_FILE"]

# java -jar /home/sdsm/fast/apps/SDMBNapps.jar -cf   /home/sdsm/fast/apps/Aruba_FAST_testTimedMoveAll.prop > /home/sdsm/output.txt &"'
# java -jar ./apps/SDMBNapps.jar -cf   ./apps/${expirment}_FAST_testTimedMoveAll.prop
