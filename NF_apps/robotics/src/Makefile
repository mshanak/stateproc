# Compiler
CXX = g++

# Compiler flags
CXXFLAGS = -std=c++17  -lsdmbn -lboost_system -lboost_thread -lpthread

# Source directory
SRC_DIR = src

# Source directory
OUT_DIR = ../

# leader and follower targets
TARGETS = follower leader

# #Leader target
# LEADER_TARGET = leader
# LEADER_SRCS =  server_states.cpp server.cpp   # Source files
# LEADER_OBJS = $(LEADER_SRCS:.cpp=.o) # Object files


# # Follower
# FOLLOWER_TARGET = follower
# FOLLOWER_SRCS = server_states.cpp server.cpp
# FOLLOWER_OBJS = $(FOLLOWER_SRCS:.cpp=.o) # Object files


# Follower
FOLLOWER_TARGET2 = follower
FOLLOWER_SRCS2 = follower_states.cpp follower_main.cpp ./teleop/follower.cpp ./teleop/network_server.cpp ./extra/serialize.cpp ./extra/RoboticsAppStatistic.cpp ./extra/common.cpp
FOLLOWER_OBJS2 = $(FOLLOWER_SRCS2:.cpp=.o) # Object files
FOLLOWER2_CXXFLAGS = -std=c++17  -lsdmbn -lboost_system -lboost_thread -lpthread -ljson-c


#Leader target
LEADER2_TARGET = leader
LEADER2_SRCS =  leader_states.cpp leader_main.cpp  ./teleop/leader.cpp ./teleop/network_client.cpp ./extra/serialize.cpp ./extra/RoboticsAppStatistic.cpp ./extra/common.cpp # Source files
LEADER2_OBJS = $(LEADER2_SRCS:.cpp=.o) # Object files
LEADER2_CXXFLAGS = -std=c++17  -lsdmbn -lboost_system -lboost_thread -lpthread -ljson-c

all: $(TARGETS)

# leader: $(LEADER_OBJS)
# 	$(CXX) -o $(LEADER_TARGET) $(LEADER_OBJS) $(CXXFLAGS)

# follower: $(FOLLOWER_OBJS)
# 	$(CXX) -o $(FOLLOWER_TARGET) $(FOLLOWER_OBJS) $(CXXFLAGS)
leader: $(LEADER2_OBJS)
	$(CXX) -o $(OUT_DIR)$(LEADER2_TARGET) $(LEADER2_OBJS) $(LEADER2_CXXFLAGS)

follower: $(FOLLOWER_OBJS2)
	$(CXX) -o $(OUT_DIR)$(FOLLOWER_TARGET2) $(FOLLOWER_OBJS2) $(FOLLOWER2_CXXFLAGS)



# leader: $(LEADER_OBJS)
# 	$(CXX)  -o server server_states.cpp server.o $(CXXFLAGS)

%.o: %.cpp
	$(CXX) -c $< -o $@

clean:
	rm -f $(TARGETS) $(LEADER2_OBJS) $(FOLLOWER_OBJS2)

.PHONY: all clean
