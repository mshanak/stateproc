package edu.wisc.cs.wisdom.sdmbn.json.proc;

import edu.wisc.cs.wisdom.sdmbn.PerflowKey;
import edu.wisc.cs.wisdom.sdmbn.json.AllFieldsMessage;
import edu.wisc.cs.wisdom.sdmbn.json.Message;
import edu.wisc.cs.wisdom.sdmbn.json.MessageException;

public class PrepareFlowsForTransferAckMessage extends Message {
	/***
	 * the (count) used to limit the number of flows to be selected , if (count == 0) then select all
	 */
	public int count;

	/***
	 * the (items_count) used to limit the number of flows to be selected , if (items_count == 0) then select all
	 * @param id
	 * @param items_count
	 */
	public PrepareFlowsForTransferAckMessage(int id,PerflowKey key, int count)
	{ 
		super(Message.COMMAND_PREPARE_FLOWS_FOR_TRANSFER_ACK,id); 
		this.count=count;
	}
	
	public PrepareFlowsForTransferAckMessage(int id)
	{ 
		super(Message.COMMAND_PREPARE_FLOWS_FOR_TRANSFER_ACK,id); 		
	}
	
	//this constucter will be used to create an object based on the response from the client
	public PrepareFlowsForTransferAckMessage(AllFieldsMessage msg) throws MessageException
	{
		super(msg);
		if (!msg.type.equals(Message.COMMAND_PREPARE_FLOWS_FOR_TRANSFER_ACK))
		{
			throw new MessageException(String.format("Cannot construct %s from message of type %s",
							this.getClass().getSimpleName(), msg.type), msg); 
		}
		this.count=msg.count;
	}
	public String toString()
	{
		return "{id="+id+",type=\""+type+"\",key=\"+key+\" ,itemscount="+count	+"}";
	}
}
