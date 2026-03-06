package edu.wisc.cs.wisdom.sdmbn.operation;

import java.io.FileWriter;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Collections;
import java.util.Iterator;
import java.util.List;
import java.util.Random;
import java.util.concurrent.CompletableFuture;
import java.util.concurrent.ConcurrentLinkedQueue;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;

import org.openflow.protocol.OFPort;

import net.floodlightcontroller.core.IOFSwitch;
import net.floodlightcontroller.routing.IRoutingService;
import net.floodlightcontroller.core.IFloodlightProviderService;

import edu.wisc.cs.wisdom.sdmbn.Middlebox;
import edu.wisc.cs.wisdom.sdmbn.PerflowKey;
import edu.wisc.cs.wisdom.sdmbn.Parameters.Guarantee;
import edu.wisc.cs.wisdom.sdmbn.Parameters.Optimization;
import edu.wisc.cs.wisdom.sdmbn.Parameters.Scope;
import edu.wisc.cs.wisdom.sdmbn.core.ReprocessEvent;
import edu.wisc.cs.wisdom.sdmbn.core.SdmbnManager;
import edu.wisc.cs.wisdom.sdmbn.core.StateChunk;
import edu.wisc.cs.wisdom.sdmbn.json.DisableEventsMessage;
import edu.wisc.cs.wisdom.sdmbn.json.EnableEventsMessage;
import edu.wisc.cs.wisdom.sdmbn.json.EventsAckMessage;
import edu.wisc.cs.wisdom.sdmbn.json.GetMultiflowAckMessage;
import edu.wisc.cs.wisdom.sdmbn.json.GetMultiflowMessage;
import edu.wisc.cs.wisdom.sdmbn.json.GetPerflowAckMessage;
import edu.wisc.cs.wisdom.sdmbn.json.GetPerflowMessage;
import edu.wisc.cs.wisdom.sdmbn.json.Message;
import edu.wisc.cs.wisdom.sdmbn.json.MessageException;
import edu.wisc.cs.wisdom.sdmbn.json.PutAckMessage;
import edu.wisc.cs.wisdom.sdmbn.json.PutMultiflowAckMessage;
import edu.wisc.cs.wisdom.sdmbn.json.PutPerflowAckMessage;
import edu.wisc.cs.wisdom.sdmbn.json.ReprocessMessage;
import edu.wisc.cs.wisdom.sdmbn.json.StateMessage;
import edu.wisc.cs.wisdom.sdmbn.json.StateMultiflowMessage;
import edu.wisc.cs.wisdom.sdmbn.json.StatePerflowMessage;
import edu.wisc.cs.wisdom.sdmbn.utils.PacketUtil;

import edu.wisc.cs.wisdom.sdmbn.stateforwarding.DirectStateForwarding;

//import edu.wisc.cs.wisdom.sdmbn.json.DestinationInfoMessage; // for test only

public class MoveOperation extends Operation {
	// Arguments provided in constructor
	public Middlebox src;
	private Middlebox dst;
	private PerflowKey key;
	private Scope scope;
	private Guarantee guarantee;
	private Optimization optimization;
	private short inPort;
	public static int ExperimentID;
	// Operation state
	private boolean getPerflowAcked;
	private boolean getMultiflowAcked;
	private volatile int getPerflowCount;
	private volatile int getMultiflowCount;
	private volatile int putPerflowAcks;
	private volatile int putMultiflowAcks;
	private boolean bufferingEnabled;
	private boolean performedPhaseTwo;
	private byte[] lastPacket;
	private boolean immediateRelease;

	// State and event processing
	private ConcurrentLinkedQueue<ReprocessEvent> eventsList;
	private ConcurrentLinkedQueue<StateChunk> statesList;
	private ExecutorService threadPool;

	// Statistics
	private boolean isFirstStateRcvd;
	private boolean isFirstAckRcvd;

	private long moveStart;
	private int srcEventCount;
	private volatile int packetCount;
	private boolean completed;
	private int transfered_states_limit=0;
	public static double db_threshold=0.000;
	public static  int DB_is_adaptive=0;
	public static  int DB_send_feedback=0;
	public static  int DB_selective_feedback_threshold=0;
	
	public MoveOperation(IOperationManager manager, Middlebox src, Middlebox dst, PerflowKey key, Scope scope,
			Guarantee guarantee, Optimization optimization, short inPort) {
		// Store arguments
		super(manager);
		this.src = src;
		this.dst = dst;
		this.key = key;
		this.scope = scope;
		this.guarantee = guarantee;
		this.optimization = optimization;
		this.inPort = inPort;

		// Initialize operation state variables
		this.getPerflowAcked = false;
		this.getMultiflowAcked = false;
		this.getPerflowCount = 0;
		this.getMultiflowCount = 0;
		this.putPerflowAcks = 0;
		this.putMultiflowAcks = 0;
		this.bufferingEnabled = false;
		this.performedPhaseTwo = false;
		this.lastPacket = null;
		this.immediateRelease = false;
		this.completed = false;

		// Initialize state and event processing variables
		this.eventsList = new ConcurrentLinkedQueue<ReprocessEvent>();
		this.statesList = new ConcurrentLinkedQueue<StateChunk>();
		this.threadPool = Executors.newCachedThreadPool();

		// Initialize statistics variables
		this.isFirstStateRcvd = false;
		this.moveStart = -1;
		this.srcEventCount = 0;
		this.packetCount = 0;

	}



	@Override
	public int execute() {
		//this.moveStart = System.currentTimeMillis();

		// [PROC]
		SdmbnManager mgr = (SdmbnManager) this.manager;
		mgr.procManager.setOperation(this);

		if( MoveOperation.ExperimentID >= 1 && MoveOperation.ExperimentID <= 4 || 
				MoveOperation.ExperimentID >= 17 && MoveOperation.ExperimentID <= 20 	
				) {
			//NO DB
		}else if(MoveOperation.ExperimentID >= 5 && MoveOperation.ExperimentID <= 8 ||
				MoveOperation.ExperimentID >= 21 && MoveOperation.ExperimentID <= 24
				) {
			//with DB
			try {
				//int is_adaptive, double db_threshold
				mgr.procManager.send_enableDeadbands(this.getId(),this.dst,DB_is_adaptive,db_threshold);
				// int send_feedback, int selective_feedback_threshold)
				mgr.procManager.send_enableLinearPrediction(this.getId(),this.src,DB_send_feedback,DB_selective_feedback_threshold);
			} catch (MessageException e) {
				e.printStackTrace();
			}
		}else if(MoveOperation.ExperimentID >= 9 && MoveOperation.ExperimentID <= 12 ||
				MoveOperation.ExperimentID >= 25 && MoveOperation.ExperimentID <= 28
				) {
			// with DB (adaptive DB)
			// Feedback (state transfer)
			try {
				//int is_adaptive, double db_threshold
				mgr.procManager.send_enableDeadbands(this.getId(),this.dst,DB_is_adaptive,db_threshold);
				// int send_feedback, int selective_feedback_threshold)
				mgr.procManager.send_enableLinearPrediction(this.getId(),this.src,DB_send_feedback,DB_selective_feedback_threshold);
			} catch (MessageException e) {
				e.printStackTrace();
			}
	
		}else if(MoveOperation.ExperimentID >= 13 && MoveOperation.ExperimentID <= 16 ||
				MoveOperation.ExperimentID >= 29 && MoveOperation.ExperimentID <= 32
				) {
			// with DB 
			// with Feedback (adaptive DB)
			// with Selective State transfer
			//int is_adaptive, double db_threshold
			try {
				//int is_adaptive, double db_threshold
				mgr.procManager.send_enableDeadbands(this.getId(),this.dst,DB_is_adaptive,db_threshold);

				// send_enableLinearPrediction(int id,Middlebox mb,  int send_feedback, int selective_feedback_threshold)				
				mgr.procManager.send_enableLinearPrediction(this.getId(),this.src,DB_send_feedback,DB_selective_feedback_threshold);
			} catch (MessageException e) {
				e.printStackTrace();
			}
		}
		
		///Cars APP
//		No compression
		else if(	(MoveOperation.ExperimentID >= 50 && MoveOperation.ExperimentID <= 53) ||
				 	(MoveOperation.ExperimentID >= 58 && MoveOperation.ExperimentID <= 61) ||  
				 	(MoveOperation.ExperimentID >= 66 && MoveOperation.ExperimentID <= 69) ||
				 	(MoveOperation.ExperimentID >= 74 && MoveOperation.ExperimentID <= 77) ||
				 	(MoveOperation.ExperimentID >= 82 && MoveOperation.ExperimentID <= 85) ||
				 	(MoveOperation.ExperimentID >= 90 && MoveOperation.ExperimentID <= 93)				 	
				) {
			try {
				mgr.procManager.prepareFlowsForTransfer(this.getId(), src, this.key, 0);
			} catch (MessageException e) {
				e.printStackTrace();
			}
		}
		//With compression
		else if(	(MoveOperation.ExperimentID >= 54 && MoveOperation.ExperimentID <= 57) ||
					(MoveOperation.ExperimentID >= 62 && MoveOperation.ExperimentID <= 65) ||
				 	(MoveOperation.ExperimentID >= 70 && MoveOperation.ExperimentID <= 73) ||  
				 	(MoveOperation.ExperimentID >= 78 && MoveOperation.ExperimentID <= 81) ||
				 	(MoveOperation.ExperimentID >= 86 && MoveOperation.ExperimentID <= 89) ||
				 	(MoveOperation.ExperimentID >= 94 && MoveOperation.ExperimentID <= 97) 	
				) {			
				try {
//					mgr.procManager.send_enableResponseCaching(this.getId(),this.src);
					mgr.procManager.send_enableStateCompression(this.getId(),this.src,1);
					mgr.procManager.send_enableStateCompression(this.getId(),this.dst,1);
					mgr.procManager.prepareFlowsForTransfer(this.getId(), src, this.key, 0);
				} catch (MessageException e) {
					e.printStackTrace();
				}
			}
//		else if(MoveOperation.ExperimentID >= 58 && MoveOperation.ExperimentID <= 83) {
//			
//			try {
////				mgr.procManager.prepareFlowsForTransfer(this.getId(), src, this.key, 0);
//				mgr.procManager.send_enableStateCompression(this.getId(),this.src,1);
//				mgr.procManager.send_enableStateCompression(this.getId(),this.dst,1);
//				mgr.procManager.prepareFlowsForTransfer(this.getId(), src, this.key, 0);
//			} 
//			catch (MessageException e) {
//				
//			}
//		}

		
//		else if(MoveOperation.ExperimentID >= 62 && MoveOperation.ExperimentID <= 65) {
//			
//			try {
//				mgr.procManager.prepareandTransferFlows(this.getId(), src, this.key, 0);
//			} 
//			catch (MessageException e) {
//				
//			}
//		}
		
		
//		try {
//		mgr.procManager.send_enableResponseCaching(this.getId(),this.src);
//		
//	} catch (MessageException e) {
//		// TODO Auto-generated catch block
//		e.printStackTrace();
//	}
//
//		try {
//			mgr.procManager.send_enableDeadbands(this.getId(),this.dst);
//			mgr.procManager.send_enableLinearPrediction(this.getId(),this.src,5);
//		} catch (MessageException e) {
//			// TODO Auto-generated catch block
//			e.printStackTrace();
//		}
//		
//		return 0;
//		if(MoveOperation.ExperimentID==12 || MoveOperation.ExperimentID==14 || MoveOperation.ExperimentID==16) {
//			mgr.procManager.enableNewFlowsBuffer(this.dst,this.getId());
//		}	   
//	
//
//		if( MoveOperation.ExperimentID==13
//		|| MoveOperation.ExperimentID==15 || MoveOperation.ExperimentID==17) {
//			mgr.procManager.enableNewFlowsDropPkts(this.dst,this.getId());
//		}
//
//
//		
//		if(MoveOperation.ExperimentID==12 || MoveOperation.ExperimentID==13  
//		|| MoveOperation.ExperimentID==14 || MoveOperation.ExperimentID==15 
//		|| MoveOperation.ExperimentID==16 || MoveOperation.ExperimentID==17) {
//			
//			//0. get the flows info from src NF
//			// mgr.procManager.getFlowsInfo(this.getId(), src, 0);
//			//2. send prepare command
//			try {
//				//2. send prepare command
//				// SdmbnManager mgr = (SdmbnManager) this.manager;
//				mgr.procManager.prepareFlowsForTransfer(this.getId(), src, this.key, 0);
//	
//			} 
//			catch (MessageException e) {
//				
//			}
//
//			
//		}
//
		return this.getId();
	}

	//these are the dist ip address
	// String one_match_keys[]= { "23.15.38.145","172.217.22.3", "91.189.89.88","18.233.201.37","172.217.16.130","173.194.188.9"} ; //1 matching key
	// String multiple_match_keys[]= {"192.168.5.164", "172.217.22.97",} ; //6 keys
	// String multiple_match_keys2[]= {"172.217.22.46"} ;//14 key "172.217.22.46"
	
	// String getRandomElement(String arr[]) {
	// 	List<String> list = Arrays.asList(arr);
    //     Collections.shuffle(list, new Random());
    //     return list.get(0);
	// }
	public void receiveFlowsInfo(PerflowKey keys[],int hashkey) {

		
//		try {
//			//2. send prepare command
//			SdmbnManager mgr = (SdmbnManager) this.manager;
//			mgr.procManager.prepareFlowsForTransfer(this.getId(), src, this.key, 0);
//
//		} 
//		catch (MessageException e) {
//			return ;
//		}
	}

	public void receivePrepareFlowsForTransferAck(int flows_count,int hashkey) {
		try {
			this.getPerflowAcked = true;
			this.getPerflowCount = 1;//flows_count;
			
			//2.5 update the switch forwarding roles for this key
			// this.updateForwardingToDstPerFlow(this.key,hashkey);
//			this.updateForwardingToDst();

			SdmbnManager mgr = (SdmbnManager) this.manager;
			this.moveStart = System.currentTimeMillis();
			mgr.procManager.setStartTime(this.moveStart );	//todo

			// this.updateForwardingToDstPerFlow(this.key,hashkey);
			mgr.procManager.send_transferPreparedFlows(this.getId(),this.src);
		} 
		catch (MessageException e) {
			return ;
		}
	}
	
//	public int transferPreparedStates(PerflowKey key) {	
//			
//			try {
//				SdmbnManager mgr = (SdmbnManager) this.manager;				
//
//				this.moveStart = System.currentTimeMillis();
//				mgr.procManager.setStartTime(this.moveStart );						
//				
//				mgr.procManager.prepareFlowsForTransfer(this.getId(), src, this.key, 0);
//			} 
//			catch (MessageException e) {
//				return -1;
//			}
//
//		return this.getId();
//	}
//	
	public int issueGet() {

		GetPerflowMessage getPerflow = null;

		GetMultiflowMessage getMultiflow = null;
		if (Scope.PERFLOW == this.scope || Scope.PF_MF == this.scope) {
			boolean raiseEvents = true;
			if (this.guarantee == Guarantee.NO_GUARANTEE || this.optimization == Optimization.NO_OPTIMIZATION
					|| this.optimization == Optimization.PZ) {
				raiseEvents = false;
			}
			getPerflow = new GetPerflowMessage(this.getId(), this.key, raiseEvents);
			try {
				SdmbnManager mgr = (SdmbnManager) this.manager;
//				mgr.procManager.send_getFlowsInfo(this.getId(), src, 0);
				
				mgr.procManager.prepareFlowsForTransfer(this.getId(), src, this.key, 0);
			
				
//				this.src.getStateChannel().sendMessage(getPerflow);
			} // getPerFlow message is sent from here
			catch (MessageException e) {
				return -1;
			}

			// DestinationInfoMessage destInfo = new DestinationInfoMessage(this.getId(),
			// this.key, this.dst.stateIp, this.dst.statePort);

			// log.debug("FAST: what's going on: {}", destInfo instanceof
			// DestinationInfoMessage);

			// try
			// { this.src.getStateChannel().sendMessage(destInfo); } // getPerFlow message
			// is sent from here
			// catch(MessageException e)
			// {
			// log.error("Failed to send destination info.");
			// log.debug("Message: {}", e.toString());
			// }
		}
		if (Scope.MULTIFLOW == this.scope || Scope.PF_MF == this.scope) {
			getMultiflow = new GetMultiflowMessage(this.getId(), this.key);
			try {
				this.src.getStateChannel().sendMessage(getMultiflow);
			} catch (MessageException e) {
				return -1;
			}
		}

		if (null == getPerflow && null == getMultiflow) {
			log.error("Scope needs to be 'PERFLOW', 'MULTIFLOW' or 'PF_MF'");
			return -1;
		}

		return this.getId();
	}

	@Override
	public void receiveStatePerflow(StatePerflowMessage msg) {
		this.receiveStateMessage(msg);
	}

	@Override
	public void receiveStateMultiflow(StateMultiflowMessage msg) {
		this.receiveStateMessage(msg);
	}

	private void receiveStateMessage(StateMessage msg) {
		if (!this.isFirstStateRcvd) {
//			this.moveStart = System.currentTimeMillis();
			log.debug("Move Start ({})", this.getId());
			this.isFirstStateRcvd = true;
		}

		// Add state chunk to list of state associated with this operation
		// If hashkey exists, simply store msg. Otherwise, create new chunk
		StateChunk chunk = obtainStateChunk(msg.hashkey);
		chunk.storeStateMessage(msg, this.dst);

		if (optimization == Optimization.NO_OPTIMIZATION || optimization == Optimization.LL) {
			this.statesList.add(chunk);
		} else {
			this.threadPool.submit(chunk);
			// chunk.call();
		}
	}

	// int update_counter=0;
	@Override
	public void receivePutPerflowAck(PutPerflowAckMessage msg) {
		 SdmbnManager mgr = (SdmbnManager) this.manager;

		if (!this.isFirstAckRcvd) {
//			this.moveStart = System.currentTimeMillis();
//			// this.moveStart = System.nanoTime();
//			mgr.procManager.setStartTime(System.currentTimeMillis());
//			log.debug("First putPerflowAck ({})", this.getId());
			this.isFirstAckRcvd = true;
		}
		// update_counter++;
		addResult();

	
	
		// if(MoveOperation.ExperimentID==2) {
		// 	this.updateForwardingToDstPerFlow(msg.key,msg.hashkey);
		// }
		
		//
		// if (this.guarantee != Guarantee.NO_GUARANTEE) {
		 //PROC: process the events (controller cached packets) for this flow only
		//   this.processEventsPerFlow(msg.hashkey);
		// //PROC: send a command to the dist. to start processing the buffer for the flow
		if( MoveOperation.ExperimentID==12 || MoveOperation.ExperimentID==14 || MoveOperation.ExperimentID==16) {
			mgr.procManager.disableNewFlowsBuffer(this.dst, this.getId()); //this to stop creating buffer filter for new flows 
		   	mgr.procManager.startFlowBufferProcessing(this.getId(), this.dst, msg.key, true);
		}
		// }

		this.putPerflowAcks++;
		this.receivePutAck(msg);

	}

	@Override
	public void receivePutMultiflowAck(PutMultiflowAckMessage msg) {
		this.putMultiflowAcks++;
		this.receivePutAck(msg);
	}

	private void receivePutAck(PutAckMessage msg) {
		if (!this.completed) {
			StateChunk chunk = obtainStateChunk(msg.hashkey);

			// Indicate state chunk has been acked
			chunk.receivedPutAck();
			checkIfStateMoved();
		} else
			return;

	}

	@Override
	public void receiveReprocess(ReprocessMessage msg, Middlebox from) {
		// for PROC
		// log.info(String.format("PROC: reciveed receiveReprocess
		// hashkey=%d",msg.hashkey));

		// FIXME for order preserving move with early_release optimization, we need to
		// maintain a global
		// linked map of event, state_chunk. When we receive put ack for a state_chunk,
		// we should release events
		// from the head upto the point where we encounter an event which does not
		// belong to this state chunk.
		// Currently, we release all events pertaining to the acked state_chunk
		// irrespective of whether there are
		// other events in the queue before these events
		if (this.guarantee == Guarantee.NO_GUARANTEE) {
			log.warn("Event received for Move operation without any guarantees");
			assert false; // Should not receive any events for NONE(no_guarantees) option
		} else if (from == this.src) {
			this.srcEventCount++;
			ReprocessEvent event = new ReprocessEvent(msg, this.dst);
			event.eventId = this.srcEventCount;
			// log.debug("FAST: get host", this.src.getHost());
			// (String.format("[CONT_ENTER] %d : entering controller", event.eventId));

			if (this.immediateRelease) {
				// irrespective of the optimization, this implies
				// the state transfer is complete
				// so go ahead and process the event directly
				// no need to check which particular flow it belongs to
				this.threadPool.submit(event);
				// event.process();
				return;
			}
			if (this.optimization != Optimization.PZ_LL_ER) {
				// No early release optimization
				// No need of mapping the events to state chunks
				// put them all in one queue
				this.eventsList.add(event);
				// log.info(String.format("PROC: revent added to the list hashkey=%d,
				// list_size=%d",msg.hashkey,this.eventsList.size()));
			} else {
				// early release optimization has been requested for
				StateChunk stateChunk = obtainStateChunk(msg.hashkey);
				// the event is now associated with corresponding state chunk
				if (stateChunk.isAcked()) {
					this.threadPool.submit(event);
				} else {
					stateChunk.receivedReprocess(event);
				}
			}
		} else {
			// This part is for order preserving move
			// we have received event from destination, check if this is for "last packet"
			// and if yes, disable events
			if (null == this.lastPacket) {
				return;
			}
			byte[] packet = ReprocessEvent.base64_decode(msg.packet);
			packet = PacketUtil.setFlag(packet, PacketUtil.FLAG_NONE);
			if (Arrays.equals(this.lastPacket, packet)) {
				// Disable events at destination
				disableEventGeneration(this.dst);
			}
		}
	}

	@Override
	public void receiveGetPerflowAck(GetPerflowAckMessage msg) {
		log.debug("Completed state per-flow state get");
		this.getPerflowAcked = true;
		this.getPerflowCount = msg.count;
		if (optimization == Optimization.NO_OPTIMIZATION || optimization == Optimization.LL) {
			// log.debug("Tung: I am here for no optimization check");
			if (this.scope == Scope.PF_MF && this.getMultiflowAcked == false) {
				return;
			}
			releaseBufferedStates();
		} else {
			checkIfStateMoved();
			// log.debug("Tung: I am here to check state moved");
		}

		// TODO: (PROC) invoke only for one flow to start processing the buffer at the
		// destination
		// { this.threadPool.invokeAll(this.eventsList); }

	}

	@Override
	public void receiveGetMultiflowAck(GetMultiflowAckMessage msg) {
		log.debug("Completed state multi-flow state get");
		this.getMultiflowAcked = true;
		this.getMultiflowCount = msg.count;
		if (optimization == Optimization.NO_OPTIMIZATION || optimization == Optimization.LL) {
			if (this.scope == Scope.PF_MF && this.getPerflowAcked == false) {
				return;
			}
			releaseBufferedStates();
		} else {
			if (!this.completed)
				checkIfStateMoved();
		}
	}

	private void releaseBufferedStates() {
		if (!this.statesList.isEmpty()) {
			// if we are here, this operation does not use early release optimization
			// release the globally held events
			try {
				this.threadPool.invokeAll(this.statesList);
			} catch (InterruptedException e) {
				log.error("Failed to release all events");
				this.fail();
				return;
			}
		}
	}

	private void checkIfStateMoved() {
		// boolean completed = false;
		switch (this.scope) {
			case PERFLOW:
				// log.debug("Tung: number of putAck ({})", this.putPerflowAcks);
				// log.debug("Tung: number of getPerFlow count ({})", this.getPerflowCount);
				//
				completed = (this.getPerflowAcked && (this.putPerflowAcks >= this.getPerflowCount));
				break;
			case MULTIFLOW:
				completed = (this.getMultiflowAcked && (this.putMultiflowAcks == this.getMultiflowCount));
				break;
			case PF_MF:
				completed = (this.getPerflowAcked && this.getMultiflowAcked
						&& (this.putPerflowAcks == this.getPerflowCount)
						&& (this.putMultiflowAcks == this.getMultiflowCount));
				break;
		}

		if (this.completed) {
			log.debug(String.format(" --- --- Completed all state transfer, flows  count=%d", this.getPerflowCount));
			long stateMoveEnd = System.currentTimeMillis();
			long stateMoveTime = stateMoveEnd - this.moveStart;
			// log.info(String.format("[MOVE_TIME] state_elapse=%d, start=%d, end=%d",
			// stateMoveTime, this.moveStart, stateMoveEnd));
			this.writeResults();
			if (this.guarantee == Guarantee.ORDER_PRESERVING) {
				enableEventGeneration(this.dst, Message.CONSTANT_ACTION_BUFFER);
			} else {
				 this.updateForwardingToDst();
			}
			// PROC: enable buffering for new flow at the client
			 SdmbnManager mgr = (SdmbnManager) this.manager;
			 mgr.procManager.disableNewFlowsBuffer(this.dst, this.getId());

			log.debug("PROC: disable buffer new connections");

			/*
			 * while (!this.eventsList.isEmpty()) { //if we are here, this operation does
			 * not use early release optimization //release the globally held events
			 * this.eventsList.poll().process(); }
			 */

			if (!this.eventsList.isEmpty()) {
				// if we are here, this operation does not use early release optimization
				// release the globally held events
				if (this.guarantee == Guarantee.ORDER_PRESERVING) {

					while (!this.eventsList.isEmpty()) {
						ReprocessEvent event = this.eventsList.remove();
						Future<Boolean> future = this.threadPool.submit(event);
						try {
							future.get();
						} catch (Exception e) {
							log.error("Failed to release event");
							this.fail();
							return;
						}
					}
				} else {
					try {
						this.threadPool.invokeAll(this.eventsList);
					} // PROC TODO: invok only for one flow
					catch (InterruptedException e) {
						log.error("Failed to release all events");
						this.fail();
						return;
					}
				}
			}

			if (this.guarantee != Guarantee.ORDER_PRESERVING) {
				// log.debug("End Move ({})", this.getId());

				long moveEnd = System.currentTimeMillis();
				long moveTime = moveEnd - this.moveStart;
				log.info(String.format("[MOVE_TIME] elapse=%d, start=%d, end=%d", moveTime, this.moveStart, moveEnd));

				this.finish();
			}
			// this.immediateRelease = true;

		}
	}

	private void processEventsPerFlow(int hashkey) {
		log.info(String.format("PROC: processEventsPerFlow start, flow hashkey=%d", hashkey));
		Iterator iterator = this.eventsList.iterator();
		int flow_events_count = 0;
		if (iterator.hasNext()) {
			ReprocessEvent elm = (ReprocessEvent) iterator.next();
			if (elm.getHashKey() == hashkey) {
				flow_events_count++;
				this.eventsList.remove(elm);
				Future<Boolean> future = this.threadPool.submit(elm);
				try {
					future.get();
				} catch (Exception e) {
					log.error("Failed to release event");
					this.fail();
					return;
				}
			}
		}
		while (iterator.hasNext()) {
			ReprocessEvent elm = (ReprocessEvent) iterator.next();
			if (elm.getHashKey() == hashkey) {
				flow_events_count++;
				this.eventsList.remove(elm);
				Future<Boolean> future = this.threadPool.submit(elm);
				try {
					future.get();
				} catch (Exception e) {
					log.error("Failed to release event");
					this.fail();
					return;
				}

			}
		}

		log.info(String.format(
				"PROC: per_flow_events finished flow hashkey=%d, processed flow events= %d , all events= %d", hashkey,
				flow_events_count, this.eventsList.size()));

	}

	private void enableEventGeneration(Middlebox mb, String action) {
		EnableEventsMessage enableEvents = new EnableEventsMessage();
		enableEvents.id = this.getId();
		enableEvents.key = this.key;
		enableEvents.action = action;
		try {
			mb.getStateChannel().sendMessage(enableEvents);
		} catch (MessageException e) {
			log.error(String.format("[Move %d] Failed to request enable events on %s", this.getId(), mb.getId()));
			this.fail();
		}
		log.debug("Requested enable events on {}", mb.getId());
	}

	private void disableEventGeneration(Middlebox mb) {
		DisableEventsMessage disableEvents = new DisableEventsMessage();
		disableEvents.id = this.getId();
		disableEvents.key = this.key;
		try {
			this.dst.getStateChannel().sendMessage(disableEvents);
		} catch (MessageException e) {
			log.error(String.format("[Move %d] Failed to request disable events on %s", this.getId(), mb.getId()));
			this.fail();
		}
		// log.info("Requested disable events on {}", mb.getId());
	}

	@Override
	public void receiveEventsAck(EventsAckMessage msg, Middlebox from) {
		if (from == this.src) {
			issueGet();
			return;
		}
		// If buffering was not enabled, then this must be the ACK for the
		// request to enable it
		if (!this.bufferingEnabled) {
			this.bufferingEnabled = true;

			// Perform phase 1 of the route update
			short[] outPorts = new short[2];
			outPorts[0] = OFPort.OFPP_CONTROLLER.getValue();
			// FIXME: We cannot send to controller and port because HP switches suck
			outPorts[1] = this.src.getSwitchPort();
			this.manager.installForwardingRules(this.dst.getSwitch(), this.inPort, outPorts, this.key);
			log.debug(String.format("[Move %d] Performed route update phase 1", this.getId()));

			long moveEnd = System.currentTimeMillis();
			long moveTime = moveEnd - this.moveStart;
			log.info(String.format("[MOVE_TIME] elapse=%d, start=%d, end=%d", moveTime, this.moveStart, moveEnd));

		} else {
			// This is the ack for disable events at destination
			// FIXME: Is it safe to assume we are done?
			// log.info("End Move");
			// log.info("#events = " + this.srcEventCount);
			// log.info("#packets = " + this.packetCount);

			long moveEndFirst = System.currentTimeMillis();
			long moveTimeFirst = moveEndFirst - this.moveStart;
			log.info(String.format("[MOVE_TIME] elapse=%d, start=%d, end=%d",
					moveTimeFirst, this.moveStart, moveEndFirst));
			this.finish();
		}

	}

	@Override
	public void receivePacket(byte[] packet, IOFSwitch inSwitch, short inPort) {
		// Ignore packets from unexpected switch ports
		if ((this.inPort != inPort) || (this.src.getSwitch() != inSwitch)) {
			// log.debug("FAST: Config port and received port: {} {}", this.inPort, inPort);
			// log.debug("FAST: Config sw and received sw: {} {}", this.src.getSwitch(),
			// inSwitch);
			// log.debug(String.format("[Move %d] Received packet from wrong switch port",
			// this.getId()));
			return;
		}

		this.packetCount++; // This shows number of inflight packets.
		// if(this.lastPacket == null) {
		this.lastPacket = PacketUtil.setFlag(packet, PacketUtil.FLAG_NONE);
		// }
		// log.debug(String.format("[Move %d] Received packet that was sent to src",
		// this.getId()));

		// FIXME: We cannot send to src & controller because HP switches
		// suck, so we must send to controller and then to src
		/*
		 * OFPacketOut send = new OFPacketOut(); ArrayList<OFAction> actions = new
		 * ArrayList<OFAction>(); OFAction outputTo = new
		 * OFActionOutput(this.src.getSwitchPort()); actions.add(outputTo);
		 * send.setActions(actions);
		 * send.setActionsLength((short)OFActionOutput.MINIMUM_LENGTH);
		 * send.setLength((short)(OFPacketOut.MINIMUM_LENGTH +
		 * send.getActionsLength())); send.setBufferId(OFPacketOut.BUFFER_ID_NONE);
		 * send.setPacketData(packet); send.setLength((short)(send.getLength() +
		 * packet.length)); try { this.src.getSwitch().write(send, null);
		 * this.src.getSwitch().flush(); } catch (Exception e) {
		 * log.error(String.format("[Move %d] Could not flush packet to src",
		 * this.getId())); this.fail(); return; }
		 */

		// Perform phase 2 of the route update once we get one packet
		if (!this.performedPhaseTwo && this.packetCount >= 1) {
			this.updateForwardingToDst();
			this.performedPhaseTwo = true;
			log.debug(String.format("[Move %d] Performed route update phase 2", this.getId()));
			this.add_csv_line("after processing buffer");
			this.addResult();
			writeResults();
		}
	}

	private void updateForwardingToDst() {
		this.manager.installForwardingRules(this.dst.getSwitch(), this.inPort, this.dst.getSwitchPort(), this.key);
		log.debug(String.format("[Move %d] Performed route update to send to dst", this.getId()));
	}

	private void updateForwardingToDstPerFlow(PerflowKey key, int hashkey) {
////		key.setNwDst(null);
//		key.setNwDstMask(null);
////		key.setNwSrc(null);
//		key.setNwSrcMask(null);
//		key.setTpSrc(null);
//		key.setTpDst(null);
//		key.setTpFlip(this.key.getTpFlip());
//		key.setDlType(this.key.getDlType());
		this.manager.installForwardingRules(this.dst.getSwitch(), this.inPort, this.dst.getSwitchPort(), key, (short)1200);
		log.debug(String.format("PROC: Performed route update for one flow ", hashkey));
		// SdmbnManager mgr=(SdmbnManager) this.manager;
		// mgr.procManager.addResult();
	}

	String timesReading = "";

	public void addResult() {
		long currentTime = System.currentTimeMillis();
		long moveTime = currentTime - this.moveStart;
		System.out.println("\nSTATE_TIMES: start time: "+ Long.toString(this.moveStart)+" ACK time: "+ Long.toString(currentTime)+", duration: "+ Long.toString(moveTime)+ " \n");

		System.out.println("moveTime" + Long.toString(moveTime));
		this.add_csv_line(Long.toString(moveTime));
	}
	public void add_csv_line(String line) {
		this.timesReading+=line+"\n";
	}

	public void writeResults() {

		// if(MoveOperation.ExperimentID==7 || MoveOperation.ExperimentID==12|| 
		// MoveOperation.ExperimentID==14 || MoveOperation.ExperimentID==16) {
		//   SdmbnManager mgr = (SdmbnManager) this.manager;
		//   mgr.procManager.writeResults();
		// }
		try {
			long currentTime = System.currentTimeMillis();
			
			//Files.createDirectories(Paths.get("./results/"));
			String folder_path="./results/exp_"+Integer.toString(MoveOperation.ExperimentID)+"/controller/";
			Files.createDirectories(Paths.get(folder_path));
			FileWriter myWriter = new FileWriter(folder_path+ Long.toString(currentTime) + "_results.csv"); // Create a FileWriter object
			myWriter.write(this.timesReading); // Write a String to the file
			myWriter.close(); // Close the FileWriter
			System.out.println(this.timesReading);
			System.out.println("Successfully wrote to the file: "+folder_path);
		} catch (IOException e) {
			System.out.println("An error occurred.");
			e.printStackTrace();
		}
	}

}
