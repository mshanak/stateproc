#!/bin/bash

export PROC_OUTPUT_DIR=$PWD/results
#export PROC_EXP_ID=7
trap exit INT
EXIT=0

function clean() {
        echo "Ctrl + C happened"
        pkill -9 java > /dev/null 
        pkill -9 python3  > /dev/null  
        pkill -9 nc > /dev/null
        pkill -9 prads > /dev/null
        mn -c        
}
function exit(){
        EXIT=1
        clean
}

duration=80
rounds=50
# make the expirments 1 -9
for expirment in 1; do
                echo "RUNNING EXP:=${expirment}"
                export PROC_EXP_ID=$expirment

                count=1
                while [ $count -le $rounds ] &&  [ $EXIT -eq 0 ] ; do

                        echo "--- Controller starting ..."
                        # java -jar ./apps/SDMBNapps.jar -cf   ./apps/FAST_testTimedMoveAll.prop > ./output_controller.txt &
                        xterm -hold -e "java -jar ./apps/SDMBNapps.jar -cf   ./apps/FAST_testTimedMoveAll.prop" &
                        PID1=$!
                        echo "PID1=${PID1}"
                        sleep 8
                        echo "--- Controller started"

                        echo "--- mininet starting ..."
                        xterm -hold -e "python3 ./tutorial_topo.py " &
                        PID2=$!
                        echo "PID1=${PID2}"
                        sleep $duration
                        echo "--- mininet started"



                        # stop the operation
                        echo "---- stopping ..."
                        kill -9 $PID1
                        kill -9 $PID2
                        sleep 10

                        #Clean all process
                        clean
                        echo "---- stopped"
                        count=$(( $count+1 ))
                done

        sleep 10
done 
exit 1
