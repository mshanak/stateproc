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

    s30013 = net.addSwitch('s30013',cls=OVSSwitch)
    host13 = net.addHost('h13');
    link = net.addLink(host13, s30013, intf=Intf)
    link.intf1.setIP('192.168.0.13',24)
    s30012 = net.addSwitch('s30012',cls=OVSSwitch)	
    s30035 = net.addSwitch('s30035',cls=OVSSwitch)    
    s30024 = net.addSwitch('s30024',cls=OVSSwitch)
    s30045 = net.addSwitch('s30045',cls=OVSSwitch)
    

    s2001 = net.addSwitch('s2001', cls=OVSSwitch)
    host1 = net.get('h1');
    link = net.addLink(host1, s2001, intf=Intf)
    link.intf1.setIP('192.168.0.1',24)
   
    s2002 = net.addSwitch('s2002', cls=OVSSwitch)
    host2 = net.get('h2')
    link = net.addLink(host2, s2002, intf=Intf)
    link.intf1.setIP('192.168.0.2',24)
    
    s2003 = net.addSwitch('s2003', cls=OVSSwitch)
    host3 = net.get('h3');
    link = net.addLink(host3, s2003, intf=Intf)
    link.intf1.setIP('192.168.0.3',24)


    s2004 = net.addSwitch('s2004', cls=OVSSwitch)
    host4 = net.get('h4');
    link = net.addLink(host4, s2004, intf=Intf)
    link.intf1.setIP('192.168.0.4',24)


    s2005 = net.addSwitch('s2005', cls=OVSSwitch)
    host5 = net.get('h5');
    link = net.addLink(host5, s2005, intf=Intf)
    link.intf1.setIP('192.168.0.5',24)
   
    intf1 = custom(TCIntf, bw=0.1)
    link = net.addLink(s30012, s2001)
    link = net.addLink(s30012, s2002)    
    link = net.addLink(s30013, s2001)
    link = net.addLink(s30013, s2003,intf=intf1)
    link = net.addLink(s30035, s2003)
    link = net.addLink(s30035, s2005)
    
    link = net.addLink(s30024, s2002)
    link = net.addLink(s30024, s2004)
    link = net.addLink(s30045, s2004)
    link = net.addLink(s30045, s2005)
    
    gate = Node( 'gate', inNamespace=False )
    link = net.addLink(gate, s2001)
    link.intf1.setIP('192.168.0.254', 24)

    # Set controller
#    c0 = RemoteController('c0', ip='127.0.0.1', port=6633)
#    net.controllers = [c0]
   
    # Run network
    net.start()

    CLI( net )
    net.stop()
