package edu.wisc.cs.wisdom.sdmbn.json.proc;

import edu.wisc.cs.wisdom.sdmbn.PerflowKey;
import edu.wisc.cs.wisdom.sdmbn.json.AllFieldsMessage;
import edu.wisc.cs.wisdom.sdmbn.json.Message;
import edu.wisc.cs.wisdom.sdmbn.json.MessageException;

public class PrepareAndTransferFlowsMessage extends Message {
	/***
	 * the (count) used to limit the number of flows to be selected , if (count == 0) then select all
	 */
	public int count;

	public PerflowKey key;
	/***
	 * the (items_count) used to limit the number of flows to be selected , if (items_count == 0) then select all
	 * @param id
	 * @param items_count
	 */
	public PrepareAndTransferFlowsMessage(int id,PerflowKey key, int items_count)
	{ 
		super(Message.COMMAND_PREPARE_AND_TRANSFER_FLOWS,id); 
		this.count=items_count;
		this.key = key;
	}
	
	public PrepareAndTransferFlowsMessage(int id)
	{ 
		super(Message.COMMAND_PREPARE_AND_TRANSFER_FLOWS,id); 		
	}
	
	//this constucter will be used to create an object based on the response from the client
	public PrepareAndTransferFlowsMessage(AllFieldsMessage msg) throws MessageException
	{
		super(msg);
		if (!msg.type.equals(Message.COMMAND_PREPARE_AND_TRANSFER_FLOWS))
		{
			throw new MessageException(String.format("Cannot construct %s from message of type %s",
							this.getClass().getSimpleName(), msg.type), msg); 
		}
		this.key = msg.key;
	}
	public String toString()
	{
		return "{id="+id+",type=\""+type+"\",key=\"+key+\" ,itemscount="+count	+"}";
	}
}
