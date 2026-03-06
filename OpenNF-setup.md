

# OpenNF Tutorial  
_Enabling Innovation in Network Function Control_

This tutorial demonstrates how to use **OpenNF** to quickly and safely move an active TCP flow from one network function (NF) to another.  
The setup was tested on **Ubuntu 14.04.1 (LTS) 64‑bit**, but should work on other Linux distributions with minor adjustments.

**Source:** https://opennf.cs.wisc.edu/tutorial
---

## 1. Install Dependencies

### Controller, Shared Library, and Tutorial
```bash
sudo apt-get install git tcpreplay mininet ant oracle-java8-installer gcc make wget
```

- Add the **WebUpd8 repository** to install Oracle Java via `apt`.  
- Stop interfering services:
```bash
sudo service openvswitch-controller stop
sudo service network-manager stop
```

- Install `json-c` manually if needed.  
- Other dependencies may also be required via `apt`.

### PRADS (Network Function used in tutorial)
```bash
sudo apt-get install libpcre3-dev libpcap-dev python-docutils
```

---

## 2. Download Code

Create a working directory:
```bash
mkdir tutorial
cd tutorial
```

- **Floodlight 0.90**:
```bash
wget http://floodlight-download.projectfloodlight.org/files/floodlight-source-0.90.tar.gz
tar xzvf floodlight-source-0.90.tar.gz
```

- **PRADS**:
```bash
git clone https://github.com/gamelinux/prads.git
cd prads
git checkout 930ff5
```

---

## 3. Download OpenNF Code

- Request access to OpenNF code via the [OpenNF request form](https://opennf.cs.wisc.edu/tutorial).  
- Download and untar the following into `tutorial/`:
  - NF controller code  
  - Shared library for NFs  
  - Applications code  
  - PRADS patch  
  - Mininet topology script  

---

## 4. Compile the Network Function

### Shared Library
```bash
cd tutorial/shared/
make
make install
```

(Optional: set `PREFIX` to install elsewhere.)

### PRADS
```bash
cd tutorial/prads/
patch -p1 < ../prads.patch
make
sudo make install
```

- If shared library installed in non-standard location, set `LDFLAGS` accordingly.

---

## 5. Compile the Controller

- Modify Floodlight’s module list file:  
`tutorial/floodlight/src/main/resources/META-INF/services/net.floodlightcontroller.core.module.IFloodlightModule`

Add:
```
edu.wisc.cs.wisdom.sdmbn.core.SdmbnManager
edu.wisc.cs.wisdom.sdmbn.apps.testing.TestTimedMoveAll
```

- Compile Floodlight:
```bash
cd tutorial/floodlight/
ant
```

- Symlink Floodlight JAR:
```bash
cd tutorial/controller/lib/
ln -s ../../floodlight-0.90/target/floodlight.jar
```

- Download **GSON JAR** into `tutorial/controller/lib/`.

- Compile controller and apps:
```bash
cd tutorial/controller/
ant

cd tutorial/apps/
ant
```

---

## 6. Configure the Demo

Edit `tutorial/apps/testTimedMoveAll.prop`:
```properties
net.floodlightcontroller.core.FloodlightProvider.openflowport = 6633
edu.wisc.cs.wisdom.sdmbn.core.SdmbnManager.stateport = 7790
edu.wisc.cs.wisdom.sdmbn.core.SdmbnManager.eventport = 7791
edu.wisc.cs.wisdom.sdmbn.apps.testing.TestTimedMoveAll.TraceReplaySwitchPort = 1
edu.wisc.cs.wisdom.sdmbn.apps.testing.TestTimedMoveAll.TraceReplayHost = 192.168.0.1
edu.wisc.cs.wisdom.sdmbn.apps.testing.TestTimedMoveAll.TraceReplayFile = youtube.pcap
```

Generate a packet capture:
```bash
cd tutorial/apps
tcpdump -i <interface> -c 25000 -w youtube.pcap tcp
```

Ensure capture contains only **IPv4 TCP packets**.

Edit `/usr/local/etc/sdmbn.conf`:
```conf
ctrl_ip = 192.168.0.254
```

---

## 7. Run the Demo

- Start controller:
```bash
cd tutorial/apps/
java -jar SDMBNapps.jar -cf testTimedMoveAll.prop
```

- Start Mininet:
```bash
cd tutorial/
sudo python tutorial_topo.py
```

- Open xterms:
```bash
mininet> xterm h1 h2 h3
```

- On **h1**:
```bash
cd tutorial/apps/
bash scripts/traceload_server.sh h1-eth0 . 192.168.0.1 8080
```

- On **h2**:
```bash
prads -i h2-eth0
```

- On **h3**:
```bash
prads -i h3-eth0
```

### Expected Behavior
- Controller acknowledges PRADS connections.  
- Trace replay starts on h1.  
- PRADS on h2 shows activity, then flow moves to h3.  
- Packet counts on h2 + h3 ≈ total packets replayed on h1.  

---

## License & Credits
Tutorial content adapted from [OpenNF Tutorial](https://opennf.cs.wisc.edu/tutorial).  
```

---

👉 Do you want me to also add a **Quickstart section** at the very top (just the essential commands in order) so you can run the demo without reading the full details?