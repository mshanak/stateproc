import pandas as pd
import matplotlib.pyplot as plt

# Load the data from CSV
data = pd.read_csv('./results/exp_4/prediction_errors.csv')

# Convert the timestamp column to datetime
data['timestamp'] = pd.to_datetime(data['timestamp'])
# Group by timestamp and calculate the mean accuracy for each group
grouped_data = data.groupby('timestamp').mean().reset_index()

# Plot the grouped data
plt.figure(figsize=(10, 6))
plt.plot(grouped_data['timestamp'], grouped_data['prediction_error'], label='prediction_error', color='blue', marker='o')
plt.fill_between(grouped_data['timestamp'], grouped_data['prediction_error'], color='blue', alpha=0.1)

# Set the title and labels
plt.title('prediction_error Over Time')
plt.xlabel('Timestamp')
plt.ylabel('Prediction Error')

# Show the legend
plt.legend()

# Display the plot
plt.show()
