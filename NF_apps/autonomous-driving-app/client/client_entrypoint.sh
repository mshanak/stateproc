#!/bin/bash

# Log environment variables for debugging (optional)
echo "Starting Car Client with SERVER_PORT=$SERVER_PORT, EXPERIMENT_ID=$EXPERIMENT_ID, MESSAGE_PER_SECOND=$MESSAGE_PER_SECOND"

# Use exec to replace the shell with the app process
exec /app/car_client "$SERVER_IP" "$SERVER_PORT"  "$DATA_FILE" "$EXPERIMENT_ID" "$MESSAGE_PER_SECOND"
