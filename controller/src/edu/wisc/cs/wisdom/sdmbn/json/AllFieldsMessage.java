package edu.wisc.cs.wisdom.sdmbn.json;

import edu.wisc.cs.wisdom.sdmbn.PerflowKey;
import edu.wisc.cs.wisdom.sdmbn.json.proc.DisableNewFlowsBufferingAckMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.EnableNewFlowsBufferingAckMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.GetFlowsInfoAckMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.GetFlowsInfoMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.PrepareFlowsForTransferAckMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.StartBufferProcessingAckMessage;
import edu.wisc.cs.wisdom.sdmbn.json.proc.TransferPreparedFlowsAckMessage;

//import edu.wisc.cs.wisdom.sdmbn.Middlebox;


public class AllFieldsMessage extends Message
{
	public int count;
	public PerflowKey key;
	public int deltype;
	public String host;
	public int pid;
	public String action;
	public int hashkey;
	public String cause;
	public int raiseEvents;
	public String state;
	public int seq;
	public String header;
	public String packet;
//	public Middlebox destMb;
	public String stateIp;
	public short statePort;
	
	//PROC
	public PerflowKey selected_keys[];
	
	public Message cast() throws MessageException
	{
		if (this.type.equals(Message.COMMAND_DELETE_MULTIFLOW))
		{ return new DelMultiflowMessage(this); }
		if (this.type.equals(Message.COMMAND_DELETE_PERFLOW))
		{ return new DelPerflowMessage(this); }
		if (this.type.equals(Message.COMMAND_DISABLE_EVENTS))
		{ return new DisableEventsMessage(this); }
		if (this.type.equals(Message.COMMAND_ENABLE_EVENTS))
		{ return new EnableEventsMessage(this); }
		if (this.type.equals(Message.COMMAND_GET_ALLFLOWS))
		{ return new GetAllflowsMessage(this); }
		if (this.type.equals(Message.COMMAND_GET_CONFIG))
		{ return new GetConfigMessage(this); }
		if (this.type.equals(Message.COMMAND_GET_MULTIFLOW))
		{ return new GetMultiflowMessage(this); }
		if (this.type.equals(Message.COMMAND_GET_PERFLOW))
		{ return new GetPerflowMessage(this); }
		if (this.type.equals(Message.COMMAND_PUT_ALLFLOWS))
		{ return new PutAllflowsMessage(this); }
		if (this.type.equals(Message.COMMAND_PUT_CONFIG))
		{ return new PutConfigMessage(this); }
		if (this.type.equals(Message.COMMAND_PUT_MULTIFLOW))
		{ return new PutMultiflowMessage(this); }
		if (this.type.equals(Message.COMMAND_PUT_PERFLOW))
		{ return new PutPerflowMessage(this); }
		if (this.type.equals(Message.EVENT_REPROCESS))
		{ return new ReprocessMessage(this); }
		if (this.type.equals(Message.RESPONSE_DELETE_MULTIFLOW_ACK))
		{ return new DelMultiflowAckMessage(this); }
		if (this.type.equals(Message.RESPONSE_DELETE_PERFLOW_ACK))
		{ return new DelPerflowAckMessage(this); }
		if (this.type.equals(Message.RESPONSE_ERROR))
		{ return new ErrorMessage(this); }
		if (this.type.equals(Message.RESPONSE_EVENTS_ACK))
		{ return new EventsAckMessage(this); }
		if (this.type.equals(Message.RESPONSE_GET_ALLFLOWS_ACK))
		{ return new GetAllflowsAckMessage(this); }
		if (this.type.equals(Message.RESPONSE_GET_CONFIG_ACK))
		{ return new GetConfigAckMessage(this); }
		if (this.type.equals(Message.RESPONSE_GET_MULTIFLOW_ACK))
		{ return new GetMultiflowAckMessage(this); }
		if (this.type.equals(Message.RESPONSE_GET_PERFLOW_ACK))
		{ return new GetPerflowAckMessage(this); }
		if (this.type.equals(Message.RESPONSE_PUT_ALLFLOWS_ACK))
		{ return new PutAllflowsAckMessage(this); }
		if (this.type.equals(Message.RESPONSE_PUT_CONFIG_ACK))
		{ return new PutConfigAckMessage(this); }
		if (this.type.equals(Message.RESPONSE_PUT_MULTIFLOW_ACK))
		{ return new PutMultiflowAckMessage(this); }
		if (this.type.equals(Message.RESPONSE_PUT_PERFLOW_ACK))
		{ return new PutPerflowAckMessage(this); }
		if (this.type.equals(Message.RESPONSE_STATE_ALLFLOWS))
		{ return new StateAllflowsMessage(this); }
		if (this.type.equals(Message.RESPONSE_STATE_CONFIG))
		{ return new StateConfigMessage(this); }
		if (this.type.equals(Message.RESPONSE_STATE_MULTIFLOW))
		{ return new StateMultiflowMessage(this); }
		if (this.type.equals(Message.RESPONSE_STATE_PERFLOW))
		{ return new StatePerflowMessage(this); }
		if (this.type.equals(Message.RESPONSE_SYN))
		{ return new SynMessage(this); }

		if (this.type.equals(Message.EXT_RESPONSE_SYN))
		{ return new ExtSynMessage(this); }

		if (this.type.equals(Message.COMMAND_PUT_DESTINATION_INFO))
		{ return new DestinationInfoMessage(this); }
		
		
		/// PROC: casting
		if (this.type.equals(Message.COMMAND_DISABLE_NEW_FLOWS_BUFFER_ACK))
		{ return new DisableNewFlowsBufferingAckMessage(this); }		
		if (this.type.equals(Message.COMMAND_ENABLE_NEW_FLOWS_BUFFER_ACK))
		{ return new EnableNewFlowsBufferingAckMessage(this); }		
		if (this.type.equals(Message.COMMAND_START_BUFFER_PROCESSING_ACK))
		{ return new StartBufferProcessingAckMessage(this); }
		if (this.type.equals(Message.COMMAND_GET_FLOWS_INFO))
		{ return new GetFlowsInfoMessage(this); }
		if (this.type.equals(Message.COMMAND_GET_FLOWS_INFO_ACK))
		{ return new GetFlowsInfoAckMessage(this); }
		if (this.type.equals(Message.COMMAND_PREPARE_FLOWS_FOR_TRANSFER_ACK))
		{ return new PrepareFlowsForTransferAckMessage(this); }		
		if (this.type.equals(Message.COMMAND_TRANSFER_PREPARED_FLOWS_ACK))
		{ return new TransferPreparedFlowsAckMessage(this); }
		
		
		throw new MessageException(String.format("Unknown type %s", this.type), 
				this);
	}
}
