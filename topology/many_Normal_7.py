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
    net = Mininet(topo=SingleSwitchTopo( k=5 ), switch=OVSSwitch,
            controller=RemoteController, intf=intf, host=host, 
            autoSetMacs=True, autoStaticArp=True)

    # Add management network
    s2 = net.addSwitch('s2', cls=StandaloneSwitch)
    for i in range(1, len(net.hosts)+1):
        host = net.get('h'+str(i))
        if i==3:
	    pass
	else:
	    link = net.addLink(host, s2, intf=Intf)
            link.intf1.setIP('192.168.0.'+str(i), 24)


    s231 = net.addSwitch('s231', cls=StandaloneSwitch)
    link = net.addLink(s2, s231)
    
    s232 = net.addSwitch('s232', cls=StandaloneSwitch)
    link = net.addLink(s232, s231)
   
    s233 = net.addSwitch('s233', cls=StandaloneSwitch)
    link = net.addLink(s233, s232)
    s234 = net.addSwitch('s234', cls=StandaloneSwitch)
    link = net.addLink(s234, s233)
    s235 = net.addSwitch('s235', cls=StandaloneSwitch)
    link = net.addLink(s235, s234)
    
    s3 = net.addSwitch('s3', cls=StandaloneSwitch)
    link = net.addLink(s235, s3)
    host3 = net.get('h3')
    link = net.addLink(host3, s3, intf=Intf)
    link.intf1.setIP('192.168.0.3',24)
    
	 
    gate = Node( 'gate', inNamespace=False )
    link = net.addLink(gate, s2)
    link.intf1.setIP('192.168.0.254', 24)

    # Set controller
#    c0 = RemoteController('c0', ip='127.0.0.1', port=6633)
#    net.controllers = [c0]
   
    # Run network
    net.start()

    CLI( net )
    net.stop()
