package edu.wisc.cs.wisdom.sdmbn.json.proc;

import edu.wisc.cs.wisdom.sdmbn.PerflowKey;
import edu.wisc.cs.wisdom.sdmbn.json.AllFieldsMessage;
import edu.wisc.cs.wisdom.sdmbn.json.Message;
import edu.wisc.cs.wisdom.sdmbn.json.MessageException;

/**
 * PROC: This message will be used to ask the shared_library to create a new
 * buffer for each new flow (at the first packet)
 */
public class EnableDeadbandsMessage extends Message {

	public int is_adaptive;
	public double db_threshold=0.1;
	
	public EnableDeadbandsMessage(int id) {
		super(Message.COMMAND_ENABLE_DEADBANDS, id);
	}
	public EnableDeadbandsMessage(int id, int is_adaptive, double db_threshold) {
		super(Message.COMMAND_ENABLE_DEADBANDS, id);
		this.is_adaptive=is_adaptive;
		this.db_threshold=db_threshold;
	}
	
	public EnableDeadbandsMessage(AllFieldsMessage msg) throws MessageException {
		super(msg);
		if (!msg.type.equals(Message.COMMAND_ENABLE_DEADBANDS)) {
			throw new MessageException(String.format("Cannot construct %s from message of type %s",
					this.getClass().getSimpleName(), msg.type), msg);
		}
	}

	public String toString() {
		return "{id=" + id + ",type=\"" + type + "\"}";
	}
}
