package edu.wisc.cs.wisdom.sdmbn.channel.proc;

import org.jboss.netty.buffer.ChannelBuffer;
import org.jboss.netty.buffer.ChannelBuffers;
import org.jboss.netty.channel.Channel;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;

import edu.wisc.cs.wisdom.sdmbn.Middlebox;
import edu.wisc.cs.wisdom.sdmbn.channel.BaseChannel;
import edu.wisc.cs.wisdom.sdmbn.core.SdmbnManager;
import edu.wisc.cs.wisdom.sdmbn.json.AllFieldsMessage;
import edu.wisc.cs.wisdom.sdmbn.json.DestinationInfoMessage;
import edu.wisc.cs.wisdom.sdmbn.json.Message;
import edu.wisc.cs.wisdom.sdmbn.json.MessageException;
import edu.wisc.cs.wisdom.sdmbn.json.ReprocessMessage;
import edu.wisc.cs.wisdom.sdmbn.json.StatePerflowMessage;
import edu.wisc.cs.wisdom.sdmbn.json.SynMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.DisableNewFlowsBufferingAckMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.DisableNewFlowsBufferingMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.DropIncommingPtksMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.EnableDeadbandsMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.EnableLinearPredictionMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.EnableNewFlowsBufferingAckMessage;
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
import edu.wisc.cs.wisdom.sdmbn.operation.Operation;

public class ProcCommandChannel extends BaseChannel {
	private static Logger log = LoggerFactory.getLogger("sdmbn." + ProcCommandChannel.class.getSimpleName());

	public ProcCommandChannel(Channel channel, SdmbnManager sdmbnManager) {
		super(channel, sdmbnManager);
		// TODO Auto-generated constructor stub
	}

	@Override
	protected void processMessage(String line) throws MessageException {
		Message msg = null;
		try {
			msg = gson.fromJson(line, AllFieldsMessage.class).cast();
		} catch (Exception e) {
			log.error(String.format("Unable to parse line: %s", line));
			return;
		}

		Operation op = null;
		if (msg.id > 0) {
			op = sdmbnManager.lookupOperation(msg.id);
			if (op == null) {
				throw new MessageException("Unknown operation: " + msg.id, msg);
			}

			if (op.isFailed()) {
				log.info(String.format("Discarded %s message for failed operation %d", msg.type, msg.id));
				return;
			}
		}

		if (msg instanceof SynMessage) {
			SynMessage syn = (SynMessage) msg;
//			log.info("[PROC] - SYN from {}.{}", syn.host, syn.pid);
			this.host = syn.host;
			this.pid = syn.pid;
			sdmbnManager.channelConnected(this);

//			// PROC: for testing only
			//Middlebox mb = sdmbnManager.obtainMiddlebox(this.getHost(), this.getPid());
			//sdmbnManager.procManager.enableNewFlowsBuffer(mb, pid);

		} else if (msg instanceof DisableNewFlowsBufferingAckMessage) {
			log.info("[PROC] - Recieved DisableNewFlowsBufferingAckMessage {}", msg);

		}else if (msg instanceof EnableNewFlowsBufferingAckMessage) {
			log.info("[PROC] - Recieved EnableNewFlowsBufferingAckMessage {}", msg);
		}else if (msg instanceof StartBufferProcessingAckMessage) {
			log.info("[PROC] - Recieved StartBufferProcessingAckMessage {}", msg);
			//PROC calculate how much time it took to process the flow
			sdmbnManager.procManager.receiveProcessBufferAck((StartBufferProcessingAckMessage)msg);
		}else if (msg instanceof GetFlowsInfoAckMessage) {
			log.info("[PROC] - Recieved GetFlowsInfoAckMessage {}", msg);
			//PROC calculate how much time it took to process the flow
			sdmbnManager.procManager.receive_GetFlowsInfoAckMessage((GetFlowsInfoAckMessage)msg);
		}else if (msg instanceof PrepareFlowsForTransferAckMessage) {
			log.info("[PROC] - Recieved PrepareFlowsForTransferAckMessage {}", msg);
			//PROC calculate how much time it took to process the flow
			sdmbnManager.procManager.receive_PrepareFlowsForTransferAckMessage((PrepareFlowsForTransferAckMessage)msg);
		}else if (msg instanceof TransferPreparedFlowsAckMessage) {
			log.info("[PROC] - Recieved TransferPreparedFlowsAckMessage {}", msg);
	
		}

	}

	@Override
	public void sendMessage(Message msg) throws MessageException {
	
		String json = null;
		if (msg instanceof StartBufferProcessingMessage) {
			json = gson.toJson((StartBufferProcessingMessage) msg);
		} 
		else if (msg instanceof DisableNewFlowsBufferingMessage) {
			json = gson.toJson((DisableNewFlowsBufferingMessage) msg);
		}
		else if (msg instanceof EnableNewFlowsBufferingMessage) {
			json = gson.toJson((EnableNewFlowsBufferingMessage) msg);
		}  
		else if (msg instanceof DropIncommingPtksMessage) {
			json = gson.toJson((DropIncommingPtksMessage) msg);
		}  
		else if (msg instanceof GetFlowsInfoMessage) {
			json = gson.toJson((GetFlowsInfoMessage) msg);
		} 
		else if (msg instanceof PrepareFlowsForTransferMessage) {
			json = gson.toJson((PrepareFlowsForTransferMessage) msg);
		}  
		else if (msg instanceof PrepareAndTransferFlowsMessage) {
			json = gson.toJson((PrepareAndTransferFlowsMessage) msg);
		}  
		else if (msg instanceof TransferPreparedFlowsMessage) {
			json = gson.toJson((TransferPreparedFlowsMessage) msg);
		} 
		else if (msg instanceof EnableDeadbandsMessage) {
			json = gson.toJson((EnableDeadbandsMessage) msg);
		} 
		else if (msg instanceof EnableLinearPredictionMessage) {
			json = gson.toJson((EnableLinearPredictionMessage) msg);
		} 
		else if (msg instanceof EnableResponseCachingMessage) {
			json = gson.toJson((EnableResponseCachingMessage) msg);
		} 
		else if (msg instanceof EnableStateCompressionMessage) {
			json = gson.toJson((EnableStateCompressionMessage) msg);
		} 
		else {
			throw new MessageException("Unexpected message type: " + msg.type, msg);
		}
		log.info("[PROC] Sending msg ID= {}", msg.id);
		ChannelBuffer buf = ChannelBuffers.buffer(4 + json.length());
		buf.writeInt(json.length());
		buf.writeBytes(json.getBytes());
		channel.write(buf);
	}

}
