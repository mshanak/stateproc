package edu.wisc.cs.wisdom.sdmbn.procmanager;

import net.floodlightcontroller.core.module.FloodlightModuleContext;

import java.io.FileWriter;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;

import org.slf4j.Logger;
import org.slf4j.LoggerFactory;

import edu.wisc.cs.wisdom.sdmbn.Middlebox;
import edu.wisc.cs.wisdom.sdmbn.PerflowKey;
import edu.wisc.cs.wisdom.sdmbn.channel.proc.ProcCommandChannel;
import edu.wisc.cs.wisdom.sdmbn.core.SdmbnManager;
import edu.wisc.cs.wisdom.sdmbn.json.MessageException;
import edu.wisc.cs.wisdom.sdmbn.json.proc.DisableNewFlowsBufferingMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.DropIncommingPtksMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.EnableDeadbandsMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.EnableLinearPredictionMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.EnableNewFlowsBufferingMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.EnableResponseCachingMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.GetFlowsInfoAckMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.GetFlowsInfoMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.PrepareAndTransferFlowsMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.PrepareFlowsForTransferAckMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.PrepareFlowsForTransferMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.StartBufferProcessingAckMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.StartBufferProcessingMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.TransferPreparedFlowsAckMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.TransferPreparedFlowsMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.EnableStateCompressionMessage;
import edu.wisc.cs.wisdom.sdmbn.operation.IOperationManager;
import edu.wisc.cs.wisdom.sdmbn.operation.MoveOperation;

/***
 * In general , this calss should have the following:
 * 1. an open channel to send commands from the controller to the library
 * 2. an open channel to receive events and ack. from the client
 * 3. a list of the middle boxes
 * 
 */
public class ProcManager {

	protected static Logger log = LoggerFactory.getLogger("stateProc.procManager");
	long moveStart = -1;
	String timesReading="";

	MoveOperation operation;
	
	public void setOperation(MoveOperation operation) {
		this.operation=operation;
	}
	// open the control channel
	// open the events channel
//	ProcessBufferOperation op;
//	public void init(FloodlightModuleContext context)
//	{
////		log.info("Initializing ProcManager");
////		Map<String,String> config = context.getConfigParams(this);		
////		short statePort = Short.parseShort(config.get("stateport"));
////		short eventPort = Short.parseShort(config.get("eventport"));	
//	}
	
//	public void sendCommand(Middlebox mb,StartBufferProcessingMessage cmd) {
//		try {
//			cmd=new StartBufferProcessingMessage(this.getId(), this.key);
//			mb.getProcCommandChannel().sendMessage(cmd);
//		} catch (MessageException e) {
//			// TODO Auto-generated catch block
//			e.printStackTrace();
//		}
//		
//	}
//	public void startProcessing(SdmbnManager manager,  Middlebox mb,PerflowKey key) {
////		log.debug(" \n*** start: startProcessing ** ");
////		if(op==null){
////			op=new ProcessBufferOperation(manager, mb);	
////			manager.putOperation(op); //this is important for the ack to be handled
////			}
////		op.startFlowBufferProcessing(key, false);//this is important for the ack to be handled
////
////		log.debug(" \n*** Finish: startProcessing ** ");
//	}
	
	/**
	 * PROC: This function will tell the mb to ceate a new buffer for the flows
	 * @param mb
	 * @param id
	 */
	public void enableNewFlowsBuffer(Middlebox mb,int id) {
		
		log.debug(" \n*** PROC: // start: sendine EnableNewFlowsBufferingMessage ** ");

		EnableNewFlowsBufferingMessage msg3 = new EnableNewFlowsBufferingMessage(id,"buffer");
		
		try {
			ProcCommandChannel ch = mb.getProcCommandChannel();
			if(ch!=null) {
				ch.sendMessage(msg3);
			}
			
		} catch (MessageException e) {
			e.printStackTrace();
		}

		
	}
	
	/**
	 * PROC: This function will tell the mb to drop all pkts for the flows
	 * @param mb
	 * @param id
	 */
	public void enableNewFlowsDropPkts(Middlebox mb,int id) {
		
		log.debug(" \n*** PROC: // start: sendine EnableNewFlowsBufferingMessage ** ");

		//EnableNewFlowsBufferingMessage msg3 = new EnableNewFlowsBufferingMessage(id,"buffer");
		EnableNewFlowsBufferingMessage msg3 = new EnableNewFlowsBufferingMessage(id,"drop-permanently");
		try {
			ProcCommandChannel ch = mb.getProcCommandChannel();
			if(ch!=null) {
				ch.sendMessage(msg3);
			}
			
		} catch (MessageException e) {
			e.printStackTrace();
		}

		
	}
	
	/**
	 * PROC: This function will tell the mb to ceate a new buffer for the flows
	 * @param mb
	 * @param id
	 */
	public void dropIncommingPtks(Middlebox mb,PerflowKey key,int id) {
		
		log.debug(" \n*** PROC: // start: sendine DropIncommingPtksMessage  ** ");

		DropIncommingPtksMessage msg = new DropIncommingPtksMessage(id,key);
		try {
			ProcCommandChannel ch = mb.getProcCommandChannel();
			if(ch!=null) {
				ch.sendMessage(msg);	
			}
			
		} catch (MessageException e) {
			e.printStackTrace();
		}

		
	}
	
	
	/**
	 * PROC: This function will tell the mb to ceate a new buffer for the flows
	 * @param mb
	 * @param id
	 */
	public void disableNewFlowsBuffer(Middlebox mb,int id) {
		log.debug(" \n*** PROC: // start: sendine DisableNewFlowsBufferingMessage ** ");

//		StartBufferProcessingMessage msg = new StartBufferProcessingMessage(this.getId());
		DisableNewFlowsBufferingMessage msg2 = new DisableNewFlowsBufferingMessage(id);
//		EnableNewFlowsBufferingMessage msg3 = new EnableNewFlowsBufferingMessage(id);
//		StartBufferProcessingMessage msg4 = new StartBufferProcessingMessage(this.getId());
		try {
			ProcCommandChannel ch = mb.getProcCommandChannel();
			if(ch!=null) {
				ch.sendMessage(msg2);
			}
		} catch (MessageException e) {
			e.printStackTrace();
		}

		
	}
	
	public void receiveProcessBufferAck(StartBufferProcessingAckMessage msg) {
		log.info("[PROC] - Recieved ProcessBufferAck {}", msg);
		this.addResult();
//		long currentTime = System.currentTimeMillis();
//		long moveTime = currentTime - this.moveStart;
//		this.timesReading+=","+Long.toString(moveTime);
//		log.info("[PROC] - Resume processing traffic for the flow after {}", moveTime);

	}

	public void startFlowBufferProcessing(int id,Middlebox mb,PerflowKey key,boolean disableBuffer) {
		log.debug(" \n*** PROC: // startFlowBufferProcessing ** ");
		StartBufferProcessingMessage msg = new StartBufferProcessingMessage(id,key,true);
		try {
			ProcCommandChannel ch = mb.getProcCommandChannel();
			if(ch!=null) {
				ch.sendMessage(msg);
			}

		} catch (MessageException e) {
			e.printStackTrace();
		}
	}
	
	
	/***
	 * This function will send a command to the NF to get the Keys for flows, 
	 * the (items_count) used to limit the number of flows to be selected , if (items_count == 0) then select all
	 * @param id
	 * @param mb
	 * @param items_count 
	 */
	public void getFlowsInfo(int id,Middlebox mb,int items_count) {
		log.debug(" \n*** PROC: // getFlowsInfo ** ");
		GetFlowsInfoMessage msg = new GetFlowsInfoMessage(id,items_count);
		try {
			ProcCommandChannel ch = mb.getProcCommandChannel();
			if(ch!=null) {
				ch.sendMessage(msg);
			}

		} catch (MessageException e) {
			e.printStackTrace();
		}
	}
	
	public void receive_GetFlowsInfoAckMessage(GetFlowsInfoAckMessage msg) {
		log.info("[PROC] - Recieved etFlowsInfoAckMessage {}", msg);
		this.operation.receiveFlowsInfo(msg.selected_keys,msg.hashCode());
//		PerflowKey key=  msg.selected_keys[0];

	}
	
	
	/***
	 * This function will send a command to the NF to get the Keys for flows, 
	 * the (items_count) used to limit the number of flows to be selected , if (items_count == 0) then select all
	 * @param id
	 * @param mb
	 * @param items_count 
	 */
	public void prepareFlowsForTransfer(int id,Middlebox mb,PerflowKey key,int items_count)throws MessageException {
		log.debug(" \n*** PROC: // prepareFlowsForTransfer ** ");
		PrepareFlowsForTransferMessage msg = new PrepareFlowsForTransferMessage(id,key,items_count);
		try {
			ProcCommandChannel ch = mb.getProcCommandChannel();
			if(ch!=null) {
				ch.sendMessage(msg);
			}

		} catch (MessageException e) {
			e.printStackTrace();
		}
	}
	
	public void prepareandTransferFlows(int id,Middlebox mb,PerflowKey key,int items_count)throws MessageException {
		log.debug(" \n*** PROC: // prepareandTransferFlows ** ");
		PrepareAndTransferFlowsMessage msg = new PrepareAndTransferFlowsMessage(id,key,items_count);
		try {
			ProcCommandChannel ch = mb.getProcCommandChannel();
			if(ch!=null) {
				ch.sendMessage(msg);
			}

		} catch (MessageException e) {
			e.printStackTrace();
		}
	}
	
	public void receive_PrepareFlowsForTransferAckMessage(PrepareFlowsForTransferAckMessage msg) throws MessageException {
		log.info("[PROC] - Recieved etFlowsInfoAckMessage {}", msg);
		this.operation.receivePrepareFlowsForTransferAck(msg.count,msg.hashCode());
	}
	
	
	
	public void send_transferPreparedFlows(int id,Middlebox mb)throws MessageException {
		log.debug(" \n*** PROC: // send_transferPreparedFlows ** ");
		TransferPreparedFlowsMessage msg = new TransferPreparedFlowsMessage(id);
		try {
			ProcCommandChannel ch = mb.getProcCommandChannel();
			if(ch!=null) {
				ch.sendMessage(msg);
			}

		} catch (MessageException e) {
			e.printStackTrace();
		}
	}
	
	
	
	
	
	public void send_enableDeadbands(int id,Middlebox mb,int is_adaptive, double db_threshold)throws MessageException {
		log.debug(" \n*** PROC: // send_transferPreparedFlows ** ");
		EnableDeadbandsMessage msg = new EnableDeadbandsMessage(id,is_adaptive, db_threshold);
		try {
			ProcCommandChannel ch = mb.getProcCommandChannel();
			if(ch!=null) {
				ch.sendMessage(msg);
			}

		} catch (MessageException e) {
			e.printStackTrace();
		}
	}
		
	
	public void send_enableLinearPrediction(int id,Middlebox mb,  int send_feedback, int selective_feedback_threshold)throws MessageException {
		log.debug(" \n*** PROC: // send_transferPreparedFlows ** ");
		EnableLinearPredictionMessage msg = new EnableLinearPredictionMessage(id, send_feedback, selective_feedback_threshold);
		try {
			ProcCommandChannel ch = mb.getProcCommandChannel();
			if(ch!=null) {
				ch.sendMessage(msg);
			}

		} catch (MessageException e) {
			e.printStackTrace();
		}
	}
	
	public void send_enableResponseCaching(int id,Middlebox mb)throws MessageException {
		EnableResponseCachingMessage msg = new EnableResponseCachingMessage(id);
		try {
			ProcCommandChannel ch = mb.getProcCommandChannel();
			if(ch!=null) {
				ch.sendMessage(msg);
			}

		} catch (MessageException e) {
			e.printStackTrace();
		}
	}
	
	
	
	public void send_enableStateCompression(int id,Middlebox mb,int enable_sparse_representation)throws MessageException {
		EnableStateCompressionMessage msg = new EnableStateCompressionMessage(id,enable_sparse_representation);
		try {
			ProcCommandChannel ch = mb.getProcCommandChannel();
			if(ch!=null) {
				ch.sendMessage(msg);
			}

		} catch (MessageException e) {
			e.printStackTrace();
		}
	}
	
	
	
	
	public void setStartTime(long startTime) {
		this.moveStart=startTime;
	}
	public void addResult() {
		long currentTime = System.currentTimeMillis();
		long moveTime = currentTime - this.moveStart;
		this.timesReading+=Long.toString(moveTime)+"\n";
	}
	public void writeResults() {
		 try {
			 long currentTime = System.currentTimeMillis();
			 String folder_path="./results/exp_"+Integer.toString(MoveOperation.ExperimentID)+"_controller_after_buffer_process/";
				Files.createDirectories(Paths.get(folder_path));
		      FileWriter myWriter = new FileWriter(folder_path+Long.toString(currentTime)+"_results_after_buffer.csv"); // Create a FileWriter object
		      myWriter.write(this.timesReading); // Write a String to the file
		      myWriter.close(); // Close the FileWriter
		      System.out.println(this.timesReading);
		      System.out.println("Successfully wrote to the file.");
		    } catch (IOException e) {
		      System.out.println("An error occurred.");
		      e.printStackTrace();
		    }
	}
	
}
