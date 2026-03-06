#Config files

Each Experiment has its own config file `.prop`,

## Robotics App
**Exp 1 - 16:**

In each `.prop`, consider to change the following:

- `TraceReplayFile = 1`, we used this field to send the EXP_Id to the `traceload_server.sh`
- `ExperimentID = 1` is used to set the EXP_ID used by the controller to store the results in the correct folder

|  Figure             | Experiment  | Description                                             | What to measure                                                | Robots count                     |   |   |   |   |   |
|---------------------|-------------|---------------------------------------------------------|----------------------------------------------------------------|----------------------------------|---|---|---|---|---|
| Fig 1               |  Exp 1 - 4  |  NO DB                                                  |  Transmission count                                            |  robots count: 1, 10, 100, 500   |   |   |   |   |   |
| Fig 1               | Exp 5 - 8   |  with DB                                                | Transmission count                                             |  (robots count: 1, 10, 100, 500) |   |   |   |   |   |
| Fig 1, Fig 2, Fig 3 | Exp 9 - 12  |                                                         | Transmission count,  State transfer time, Prediction accuracy  |  (robots count: 1, 10, 100, 500) |   |   |   |   |   |
| Fig 1, Fig 2, Fig 3 | Exp 13 - 16 | DB, Feedback (state transfer), Selective State transfer | Transmission count,  State transfer time, Prediction accuracy  |  (robots count: 1, 10, 100, 500) |   |   |   |   |   |
|                     |             |                                                         |                                                                |                                  |   |   |   |   |   |



## Cars App:
Exp 20-25


|  Figure             | Experiment  | Description  | What to measure       | Robots count                                                                                                                                                                             |   |   |   |   |   |
|---------------------|-------------|--------------|-----------------------|------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------|---|---|---|---|---|
|  Fig 1, Fig 2              |  Exp 20     |  No Caching  |  Pkts timestamps      |  cars:10                                                                                                                                                                                 |   |   |   |   |   |
| Fig1, Fig2               | Exp 21      | With Caching | Pkts timestamps       | Cars 10                                                                                                                                                                                  |   |   |   |   |   |
|Fig 3 | Exp 22 - 25 | No caching   |  State transfer time  | cars: 1, 10, 100, 500. State transfer time measured as: At the NF: beginning of preparing TO receive all acks .... Controller: from sending the SEND_PREPARED command To receive the Ack |   |   |   |   |   |
|  |             |              |                       |                                                                                                                                                                                          |   |   |   |   |   |
