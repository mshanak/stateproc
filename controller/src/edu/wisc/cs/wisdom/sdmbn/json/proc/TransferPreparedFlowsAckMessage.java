package edu.wisc.cs.wisdom.sdmbn.json.proc;

import edu.wisc.cs.wisdom.sdmbn.PerflowKey;
import edu.wisc.cs.wisdom.sdmbn.json.AllFieldsMessage;
import edu.wisc.cs.wisdom.sdmbn.json.Message;
import edu.wisc.cs.wisdom.sdmbn.json.MessageException;

public class TransferPreparedFlowsAckMessage extends Message {

	int count;
	
	public TransferPreparedFlowsAckMessage(int id)
	{ 
		super(Message.COMMAND_TRANSFER_PREPARED_FLOWS_ACK,id); 		
	}
	
	//this constucter will be used to create an object based on the response from the client
	public TransferPreparedFlowsAckMessage(AllFieldsMessage msg) throws MessageException
	{
		super(msg);
		if (!msg.type.equals(Message.COMMAND_TRANSFER_PREPARED_FLOWS_ACK))
		{
			throw new MessageException(String.format("Cannot construct %s from message of type %s",
							this.getClass().getSimpleName(), msg.type), msg); 
		}
		this.count=msg.count;
	}
	public String toString()
	{
		return "{id="+id+",type=\""+type+"}";
	}
}
