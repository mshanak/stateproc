package edu.wisc.cs.wisdom.sdmbn.json.proc;

import edu.wisc.cs.wisdom.sdmbn.PerflowKey;
import edu.wisc.cs.wisdom.sdmbn.json.AllFieldsMessage;
import edu.wisc.cs.wisdom.sdmbn.json.Message;
import edu.wisc.cs.wisdom.sdmbn.json.MessageException;

public class GetFlowsInfoAckMessage extends Message {


	public PerflowKey selected_keys[];
	
	public GetFlowsInfoAckMessage(int id, PerflowKey selected_keys[])
	{ 
		super(Message.COMMAND_GET_FLOWS_INFO_ACK,id); 
		this.selected_keys = selected_keys;
	}
	
	public GetFlowsInfoAckMessage(int id)
	{ 
		super(Message.COMMAND_GET_FLOWS_INFO_ACK,id); 		
	}
	
	//this constucter will be used to create an object based on the response from the client
	public GetFlowsInfoAckMessage(AllFieldsMessage msg) throws MessageException
	{
		super(msg);
		if (!msg.type.equals(Message.COMMAND_GET_FLOWS_INFO_ACK))
		{
			throw new MessageException(String.format("Cannot construct %s from message of type %s",
							this.getClass().getSimpleName(), msg.type), msg); 
		}
	this.selected_keys = msg.selected_keys;
	}
	public String toString()
	{
		return "{id="+id+",type=\""+type+"\"}";
	}
}
