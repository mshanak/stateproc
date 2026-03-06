#!/bin/sh

# Initialize the command
CMD="/app/path_planning"

# Append each variable to the command if it is set
[ -n "$SERVER_IP" ] && CMD="$CMD --ip $SERVER_IP"
[ -n "$SERVER_PORT" ] && CMD="$CMD --port $SERVER_PORT"
[ -n "$EXPERIMENT_ID" ] && CMD="$CMD --expirement_id $EXPERIMENT_ID"
[ -n "$EXPERIMENT_DURATION" ] && CMD="$CMD --duration $EXPERIMENT_DURATION"
[ -n "$FILTERING_CARS_FILTER_TYPE" ] && CMD="$CMD --filter-method $FILTERING_CARS_FILTER_TYPE"
[ -n "$FILTERING_CARS_FILTER_THRESHOLD" ] && CMD="$CMD --filter-threshold $FILTERING_CARS_FILTER_THRESHOLD"
[ -n "$PROC_ENABLE_STATE_COMPRESSION" ] && CMD="$CMD --enable-state-compression $PROC_ENABLE_STATE_COMPRESSION"

echo $CMD
# Execute the command
exec $CMD
