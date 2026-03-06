#!/bin/bash

bash ./build_c_projects.sh
bash ./build_java_projects.sh


export PROC_OUTPUT_DIR=$PWD/results
if [ ! -d "$PROC_OUTPUT_DIR" ]
then
    echo "Results Folder doesn't exist. Creating now: ${PROC_OUTPUT_DIR}"
    mkdir $PROC_OUTPUT_DIR
    echo "File created"
else
    echo "File exists"
fi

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

duration=150
rounds=20
# make the expirments 1 -9 (e.g. 12 13 14 15 16 17)
for expirment in 12 14 16; do
                echo "RUNNING EXP:=${expirment}"
                export PROC_EXP_ID=$expirment

                count=1
                while [ $count -le $rounds ] &&  [ $EXIT -eq 0 ] ; do

                        echo "--- Controller starting ..."
                        # java -jar ./apps/SDMBNapps.jar -cf   ./apps/FAST_testTimedMoveAll.prop > ./output_controller.txt &
                        java -jar ./apps/SDMBNapps.jar -cf   ./apps/${expirment}_FAST_testTimedMoveAll.prop &
                        PID1=$!
                        echo "PID1=${PID1}"
                        sleep 8
                        echo "--- Controller started"

                        echo "--- mininet starting ..."
                        python3 ./run_mininet.py
                        disown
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

        sleep 3
done 
exit 1
