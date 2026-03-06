package edu.wisc.cs.wisdom.sdmbn.json.proc;

import edu.wisc.cs.wisdom.sdmbn.PerflowKey;
import edu.wisc.cs.wisdom.sdmbn.json.AllFieldsMessage;
import edu.wisc.cs.wisdom.sdmbn.json.Message;
import edu.wisc.cs.wisdom.sdmbn.json.MessageException;

/**
 * PROC: This message will be used to ask the shared_library to ack after create a new buffer for new coming flows
 */
public class DisableNewFlowsBufferingAckMessage extends Message {

	public DisableNewFlowsBufferingAckMessage(int id)
	{ 
		super(Message.COMMAND_DISABLE_NEW_FLOWS_BUFFER_ACK,id); 		
	}
	
		public DisableNewFlowsBufferingAckMessage(AllFieldsMessage msg) throws MessageException
		{
			super(msg);
			if (!msg.type.equals(Message.COMMAND_DISABLE_NEW_FLOWS_BUFFER_ACK))
			{
				throw new MessageException(String.format("Cannot construct %s from message of type %s",
								this.getClass().getSimpleName(), msg.type), msg); 
			}
//			this.key = msg.key;
		}
		public String toString()
		{
			return "{id="+id+",type=\""+type+"\"}";
		}
}





