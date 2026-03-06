package edu.wisc.cs.wisdom.sdmbn.json.proc;

import edu.wisc.cs.wisdom.sdmbn.PerflowKey;
import edu.wisc.cs.wisdom.sdmbn.json.AllFieldsMessage;
import edu.wisc.cs.wisdom.sdmbn.json.Message;
import edu.wisc.cs.wisdom.sdmbn.json.MessageException;

/**
 * PROC: This message will be used to ask the shared_library to create a new buffer for each new flow (at the first packet)
 */
public class EnableNewFlowsBufferingMessage extends Message {

	String action;
	public EnableNewFlowsBufferingMessage(int id,String action)
	{ 		
		super(Message.COMMAND_ENABLE_NEW_FLOWS_BUFFER,id); 		
		this.action=action;
	}
	
		public EnableNewFlowsBufferingMessage(AllFieldsMessage msg) throws MessageException
		{
			super(msg);
			if (!msg.type.equals(Message.COMMAND_ENABLE_NEW_FLOWS_BUFFER))
			{
				throw new MessageException(String.format("Cannot construct %s from message of type %s",
								this.getClass().getSimpleName(), msg.type), msg); 
			}
//			this.action="buffer";
//			this.key = msg.key;
		}
		public String toString()
		{
			return "{id="+id+",type=\""+type+"\"}";
		}
}





