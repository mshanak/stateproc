#!/usr/bin/python

from mininet.cli import CLI
from mininet.log import setLogLevel, info, error
from mininet.net import Mininet
from mininet.topo import SingleSwitchTopo
from mininet.node import RemoteController, OVSSwitch, Node, CPULimitedHost
from mininet.link import TCIntf, Intf
from mininet.util import custom

class StandaloneSwitch(OVSSwitch):
    def __init__(self, name, **params):
        OVSSwitch.__init__(self, name, failMode='standalone', **params)
    def start(self, controllers):
        return OVSSwitch.start(self, [ ])

if __name__ == '__main__':
    setLogLevel( 'info' )

    # Create rate limited interface
    intf = custom(TCIntf, bw=50)
    host = custom(CPULimitedHost, sched='cfs', cpu=0.1)

    # Create data network
    net = Mininet(topo=SingleSwitchTopo( k=3 ), switch=OVSSwitch,
            controller=RemoteController(name="main-c",ip='127.0.0.1',port=6633), intf=intf, host=host, 
            autoSetMacs=True, autoStaticArp=True)


    # Add management network
    s2 = net.addSwitch('s2', cls=StandaloneSwitch)
    for i in range(1, len(net.hosts)+1):
        host = net.get('h'+str(i))
        link = net.addLink(host, s2, intf=Intf)
        link.intf1.setIP('10.11.0.'+str(i), 24)
        if i!=1:
           host.cmd("iptables -A INPUT -m conntrack --ctstate ESTABLISHED,RELATED -j ACCEPT")
           # host.cmd("source /home/test/01-github/fast/bro/bro/build/bro-path-dev.sh")
    gate = Node( 'gate', inNamespace=False )
    link = net.addLink(gate, s2)
    link.intf1.setIP('10.11.0.254', 24)
    host1 = net.get('h1')
    host1.cmd('ifconfig h1-eth0 mtu 65535')

    # Add state transfer network
    s3 = net.addSwitch('s3', cls=StandaloneSwitch)
    for i in range(1, len(net.hosts)+1):
        host = net.get('h'+str(i))
        link = net.addLink(host, s3, intf=Intf)
        link.intf1.setIP('10.12.1.'+str(i), 24)
        if i!=1:
           host.cmd("iptables -A INPUT -m conntrack --ctstate ESTABLISHED,RELATED -j ACCEPT")
           # host.cmd("source /home/test/01-github/fast/bro/bro/build/bro-path-dev.sh")
    

    #host1 = net.get('h1')
    #host1.cmd("ip route add default via 10.0.0.2")

    #host2 = net.get('h2')
  
    #host2.cmd("ifconfig h2-eth0 0")

    #host2.cmd("ip addr add 10.0.0.2/24 brd + dev h2-eth0")
    #host2.cmd("echo 1 > /proc/sys/net/ipv4/ip_forward")






    # Set controller
#    c0 = RemoteController('c0', ip='127.0.0.1', port=6633)
#    net.controllers = [c0]
   
    # Run network
    net.start()

    # host1.cmd("cd /home/comnetsemu/examples/stateproc/ && bash scripts/traceload_server.sh h1-eth0 . 192.168.0.1 8080")
    
    # host2 = net.get('h2')
    # host2.cmd("prads -i h2-eth0")
    # host3 = net.get('h2')
    # host3.cmd("prads -i h3-eth0")

    # CLI( net,script="miniet_exp_sccript.sh" )
    CLI( net )
    net.stop()
