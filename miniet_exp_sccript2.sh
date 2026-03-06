h1 export PROC_EXP_ID=$PROC_EXP_ID && export PROC_OUTPUT_DIR=$PROC_OUTPUT_DIR && bash apps/scripts/traceload_server.sh h1-eth0 . 192.168.0.1 8080 &
h2 export PROC_EXP_ID=$PROC_EXP_ID && export PROC_OUTPUT_DIR=$PROC_OUTPUT_DIR && prads -i h2-eth0 > h2.txt &
h3 export PROC_EXP_ID=$PROC_EXP_ID && export PROC_OUTPUT_DIR=$PROC_OUTPUT_DIR && prads -i h3-eth0 > h3.txt &
