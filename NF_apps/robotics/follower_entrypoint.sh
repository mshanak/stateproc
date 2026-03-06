#!/bin/sh

# Initialize the command
CMD="/app/follower"

# Append each variable to the command if it is set
[ -n "$SERVER_PORT" ] && CMD="$CMD --follower-port $SERVER_PORT"
[ -n "$EXPERIMENT_ID" ] && CMD="$CMD --expirement_id $EXPERIMENT_ID"
[ -n "$THRESHOLD_PROC_LINEAR_PREDICTION_FEEDBACK_RATIO_INCREMENT" ] && CMD="$CMD --threshold-increment $THRESHOLD_PROC_LINEAR_PREDICTION_FEEDBACK_RATIO_INCREMENT"
[ -n "$MAX_PROC_LINEAR_PREDICTION_FEEDBACK_RATIO" ] && CMD="$CMD --max-linear-prediction-ratio $MAX_PROC_LINEAR_PREDICTION_FEEDBACK_RATIO"
[ -n "$MIN_PROC_LINEAR_PREDICTION_FEEDBACK_RATIO" ] && CMD="$CMD --min-linear-prediction-ratio $MIN_PROC_LINEAR_PREDICTION_FEEDBACK_RATIO"

echo $CMD
# Execute the command
exec $CMD