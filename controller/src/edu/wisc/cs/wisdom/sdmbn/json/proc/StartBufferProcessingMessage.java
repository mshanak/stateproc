package edu.wisc.cs.wisdom.sdmbn.json.proc;

import edu.wisc.cs.wisdom.sdmbn.PerflowKey;
import edu.wisc.cs.wisdom.sdmbn.json.AllFieldsMessage;
import edu.wisc.cs.wisdom.sdmbn.json.Message;
import edu.wisc.cs.wisdom.sdmbn.json.MessageException;

public class StartBufferProcessingMessage extends Message {

	public PerflowKey key;
	/**
	 * if True, the shared library will disable the buffer after finish processing its content.
	 */
	public boolean disableBuffer=true;
	
	public StartBufferProcessingMessage(int id, PerflowKey key,boolean disableBuffer)
	{ 
		super(Message.COMMAND_START_BUFFER_PROCESSING,id); 
		this.key = key;
		this.disableBuffer=disableBuffer;
	}
	
	public StartBufferProcessingMessage(int id)
	{ 
		super(Message.COMMAND_START_BUFFER_PROCESSING,id); 		
	}
	
	//this constucter will be used to create an object based on the response from the client
	public StartBufferProcessingMessage(AllFieldsMessage msg) throws MessageException
	{
		super(msg);
		if (!msg.type.equals(Message.COMMAND_START_BUFFER_PROCESSING))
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
