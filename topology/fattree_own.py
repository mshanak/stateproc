#!/usr/bin/python

from mininet.cli import CLI
from mininet.log import setLogLevel, info, error
from mininet.net import Mininet
from mininet.topo import SingleSwitchTopo
from mininet.node import RemoteController, OVSSwitch, Node, CPULimitedHost
from mininet.link import TCIntf, Intf
from mininet.util import custom
from mininet.topo import Topo
import logging
import os

logging.basicConfig(filename='./fattree.log', level=logging.DEBUG)
logger = logging.getLogger(__name__)

  
"""
pod = k
iCoreLayerSwitch = (k/2)**2 number_list[0]
iAggLayerSwitch = k*k/2     number_list[1]
iEdgeLayerSwitch = k*k/2    number_list[2]
density = k/2
iHost = iEdgeLayerSwitch * density number_list[3]
"""
def calculate_numbers(k):
    number_list = [(k/2)**2,k*k/2,k*k/2,(k/2)*(k*k/2)]    
    return number_list
        

    """
    Create Switch and Host
    """

def _addSwitch(number, level, switch_list):
    for x in xrange(1, number+1):
        PREFIX = str(level) + "00"
        if x >= int(10):
            PREFIX = str(level) + "0"
        net.addSwitch(('s' + PREFIX + str(x)), cls=OVSSwitch )
        switch_list.append(('s'+ PREFIX + str(x)))
    return switch_list

def createCoreLayerSwitch(NUMBER):
    CoreSwitchList = []
    logger.debug("Create Core Layer")
    CoreSwitchList = _addSwitch(NUMBER, 1, CoreSwitchList)
    print "CoreSwitchList:",CoreSwitchList
    return CoreSwitchList

def createAggLayerSwitch(NUMBER):
    AggSwitchList = []
    logger.debug("Create Agg Layer")
    AggSwitchList = _addSwitch(NUMBER, 2, AggSwitchList)
    print "AggSwitchList:",AggSwitchList
    return AggSwitchList

def createEdgeLayerSwitch(NUMBER):
    EdgeSwitchList = []
    logger.debug("Create Edge Layer")
    EdgeSwitchList =_addSwitch(NUMBER, 3, EdgeSwitchList)
    print "EdgeSwitchList:",EdgeSwitchList
    return EdgeSwitchList

    """
    Add Link
    """
def createLink(bw_c2a=0.2, bw_a2e=0.1, bw_h2a=0.5):
    logger.debug("Add link Core to Agg.")
    end = pod/2
    for x in xrange(0, iAggLayerSwitch, end):
        for i in xrange(0, end):
            for j in xrange(0, end):
                linkopts = dict(bw=bw_c2a) 
                net.addLink(
                    CoreSwitchList[i*end+j],
                    AggSwitchList[x+i],
                    **linkopts)

    logger.debug("Add link Agg to Edge.")
    for x in xrange(0, iAggLayerSwitch, end):
        for i in xrange(0, end):
            for j in xrange(0, end):
                linkopts = dict(bw=bw_a2e) 
                net.addLink(
                    AggSwitchList[x+i], EdgeSwitchList[x+j],
                    **linkopts)

    logger.debug("Add link Edge to Host.")
    for x in xrange(0, iEdgeLayerSwitch):
        for i in xrange(0, density):
            linkopts = dict(bw=bw_h2a) 
            host = net.get('h'+str(density*x+i+1))
            link = net.addLink(
                EdgeSwitchList[x],
                host,
                intf=Intf)
            link.intf2.setIP('192.168.0.'+str(density*x+i+1),24) 	




class StandaloneSwitch(OVSSwitch):
    def __init__(self, name, **params):
        OVSSwitch.__init__(self, name, failMode='standalone', **params)
    def start(self, controllers):
        return OVSSwitch.start(self, [ ])

if __name__ == '__main__':
    setLogLevel( 'info' )

    number_list = []
    CoreSwitchList = []
    AggSwitchList = []
    EdgeSwitchList = []
    pod =4
    number_list = calculate_numbers(pod)
    host_number = number_list[3]
    iCoreLayerSwitch = number_list[0]
    iAggLayerSwitch = number_list[1]
    iEdgeLayerSwitch = number_list[2]
    density = pod/2    

    # Create rate limited interface
    intf = custom(TCIntf, bw=50)
    host = custom(CPULimitedHost, sched='cfs', cpu=0.1)

    # Create data network
    net = Mininet(topo=SingleSwitchTopo( k=host_number ), switch=OVSSwitch,
            controller=RemoteController, intf=intf, host=host, 
            autoSetMacs=True, autoStaticArp=True)

    #add fattree topo
    CoreSwitchList = createCoreLayerSwitch(iCoreLayerSwitch)
    AggSwitchList = createAggLayerSwitch(iAggLayerSwitch)
    EdgeSwitchList = createEdgeLayerSwitch(iEdgeLayerSwitch)		
    logger.debug("Finished topology creation!")

    #add Links	
    bw_c2a = 0.2
    bw_a2e = 0.1
    bw_h2a = 0.05
    createLink( bw_c2a, bw_a2e, bw_h2a)
    logger.debug("Finished adding links!")

    # Add management network
    #s2 = net.addSwitch('s2', cls=OVSSwitch)
    #for i in range(1, len(net.hosts)+1):
    #    host = net.get('h'+str(i))
    #    link = net.addLink(host, s2, intf=Intf)
    #    link.intf1.setIP('192.168.0.'+str(i), 24)
    s3001 = EdgeSwitchList[0]
    gate = Node( 'gate', inNamespace=False )
    link = net.addLink(gate, s3001)
    link.intf1.setIP('192.168.0.254', 24)

    # Set controller
#    c0 = RemoteController('c0', ip='127.0.0.1', port=6633)
#    net.controllers = [c0]
   
    # Run network
    net.start()

    CLI( net )
    net.stop()
