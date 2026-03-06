package edu.wisc.cs.wisdom.sdmbn.json.proc;

import edu.wisc.cs.wisdom.sdmbn.PerflowKey;
import edu.wisc.cs.wisdom.sdmbn.json.AllFieldsMessage;
import edu.wisc.cs.wisdom.sdmbn.json.Message;
import edu.wisc.cs.wisdom.sdmbn.json.MessageException;

public class StartBufferProcessingAckMessage extends Message {

	public PerflowKey key;
	
	public StartBufferProcessingAckMessage(int id, PerflowKey key)
	{ 
		super(Message.COMMAND_START_BUFFER_PROCESSING_ACK,id); 
		this.key = key;
	}
	
	public StartBufferProcessingAckMessage(int id)
	{ 
		super(Message.COMMAND_START_BUFFER_PROCESSING_ACK,id); 		
	}
	
	//this constucter will be used to create an object based on the response from the client
	public StartBufferProcessingAckMessage(AllFieldsMessage msg) throws MessageException
	{
		super(msg);
		if (!msg.type.equals(Message.COMMAND_START_BUFFER_PROCESSING_ACK))
		{
			throw new MessageException(String.format("Cannot construct %s from message of type %s",
							this.getClass().getSimpleName(), msg.type), msg); 
		}
		this.key = msg.key;
	}
	public String toString()
	{
		return "{id="+id+",type=\""+type+"\",key="+key	+"}";
	}
}
