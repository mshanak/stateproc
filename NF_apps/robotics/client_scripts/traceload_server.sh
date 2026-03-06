#!/bin/bash

if [[ $# -lt 2 || $# -eq 3 || $# -gt 6 ]]; then
    echo "Usage: $0 <dist-ip> <trace-dir> [<exp-id> <listen-ip> <listen-port> <dataset-mode>  [-k]]"
    exit 1
fi

DIST_IP=$1
TRACEDIR=$2


if [[ $# -gt 3 ]]; then
    EXP_ID=$3
    echo "EXP ID: $EXP_ID"
    LISTEN_IP=$4
    echo "LISTEN_IP: $LISTEN_IP"
    LISTEN_PORT=$5
    echo "LISTEN_PORT: $LISTEN_PORT"

    DATASET_MODE=$6
    echo "DATASET_MODE: $DATASET_MODE"
else
    EXP_ID=1
    LISTEN_IP=`host $HOSTNAME | cut -f4 -d' '`
    LISTEN_PORT=8080
fi

# if [[ $# -gt 6 ]]; then
#     KEEP=$7
#     echo "KEEP: $KEEP"
# fi

echo "Send data to $DIST_IP"
echo "Starting traceload server"
echo "Listening for commands on $LISTEN_IP:$LISTEN_PORT"
echo "Running Experiment ($EXP_ID) "
starting_time=$(date +%s%N)
nc $KEEP -l $LISTEN_IP $LISTEN_PORT | while read COMMAND; do
    echo $COMMAND
    TOKENS=($COMMAND)
    echo "TOKENS is: $TOKENS"
    echo "ACTION is: $ACTION"
    echo "TRACE is: $TRACE"
    echo "NUMPKTS is: $NUMPKTS"
    ACTION=${TOKENS[0]}
    TRACE=${TOKENS[1]}
    RATE=${TOKENS[2]}
    NUMPKTS=${TOKENS[3]}
    if [[ $ACTION == "start" ]]; then
    	if [[ $NUMPKTS == -1 && $RATE == -1 ]]; then
		echo "This is 1 situation"
        	tcpreplay -i $DIST_IP $TRACEDIR/$TRACE &
        elif [[ $NUMPKTS == -1 ]]; then
			echo "This is 2 situation"
			echo "NUMPKTS : $NUMPKTS"
			echo "RATE : $RATE"
			echo "client_scripts/client.py --ip $DIST_IP --port 5005 --exp_id $TRACE --dataset-mode $DATASET_MODE"
			# tcpreplay -p $RATE -i $DIST_IP $TRACEDIR/$TRACE &
            python3 client_scripts/client.py --ip $DIST_IP --port 5005 --exp_id $TRACE --dataset-mode $DATASET_MODE
        elif [[ $NUMPKTS == -1 ]]; then
			echo "This is 3 situation"
			tcpreplay -L $NUMPKTS -i $DIST_IP $TRACEDIR/$TRACE &
        else
			echo "This is 4 situation $NUMPKTS"
			tcpreplay -L $NUMPKTS -p $RATE -i $DIST_IP $TRACEDIR/$TRACE &
		fi
    elif [[ $ACTION == "stop" ]]; then
	echo "ACTION =: $ACTION"
	echo "Time to stop"
        PSLINE=`ps uwax | grep tcpreplay | grep "$TRACE"`
        PSCOLS=($PSLINE)
        KILLPID=${PSCOLS[1]}
        kill -s SIGINT $KILLPID
     fi
done
relay_time=$((($(date +%s%N) - $starting_time)/1000000))
echo "Time to replay"
echo $replay_time
