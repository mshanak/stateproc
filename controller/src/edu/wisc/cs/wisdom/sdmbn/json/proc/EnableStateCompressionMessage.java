package edu.wisc.cs.wisdom.sdmbn.json.proc;

import edu.wisc.cs.wisdom.sdmbn.PerflowKey;
import edu.wisc.cs.wisdom.sdmbn.json.AllFieldsMessage;
import edu.wisc.cs.wisdom.sdmbn.json.Message;
import edu.wisc.cs.wisdom.sdmbn.json.MessageException;

/**
 * PROC: This message will be used to ask the shared_library to create a new
 * buffer for each new flow (at the first packet)
 */
public class EnableStateCompressionMessage extends Message {

	public int enable_sparse_representation;

	public EnableStateCompressionMessage(int id) {
		super(Message.COMMAND_ENABLE_STATE_COMPRESSION, id);
	}

	public EnableStateCompressionMessage(int id,  int enable_sparse_representation) {
		super(Message.COMMAND_ENABLE_STATE_COMPRESSION, id);
		this.enable_sparse_representation=  enable_sparse_representation;
	}

	
	public EnableStateCompressionMessage(AllFieldsMessage msg) throws MessageException {
		super(msg);
		if (!msg.type.equals(Message.COMMAND_ENABLE_STATE_COMPRESSION)) {
			throw new MessageException(String.format("Cannot construct %s from message of type %s",
					this.getClass().getSimpleName(), msg.type), msg);
		}

	}

	public String toString() {
		return "{id=" + id + ",type=\"" + type + "\"}";
	}
}
