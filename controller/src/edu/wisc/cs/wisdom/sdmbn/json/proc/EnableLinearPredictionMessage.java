package edu.wisc.cs.wisdom.sdmbn.json.proc;

import edu.wisc.cs.wisdom.sdmbn.PerflowKey;
import edu.wisc.cs.wisdom.sdmbn.json.AllFieldsMessage;
import edu.wisc.cs.wisdom.sdmbn.json.Message;
import edu.wisc.cs.wisdom.sdmbn.json.MessageException;

/**
 * PROC: This message will be used to ask the shared_library to create a new
 * buffer for each new flow (at the first packet)
 */
public class EnableLinearPredictionMessage extends Message {

	/***
	 * the (count) used to set and enable sending feedback, e.g. count=4 means the
	 * Follower will send the states after 4 sequence prediction.
	 */
	public int send_feedback;
	public int selective_feedback_threshold;
	
	public EnableLinearPredictionMessage(int id) {
		super(Message.COMMAND_ENABLE_LINEAR_PREDICTION, id);

	}

	public EnableLinearPredictionMessage(int id, int send_feedback, int selective_feedback_threshold) {
		super(Message.COMMAND_ENABLE_LINEAR_PREDICTION, id);
		this.send_feedback = send_feedback;
		this.selective_feedback_threshold = selective_feedback_threshold;
	}

	public EnableLinearPredictionMessage(AllFieldsMessage msg) throws MessageException {
		super(msg);
		if (!msg.type.equals(Message.COMMAND_ENABLE_LINEAR_PREDICTION)) {
			throw new MessageException(String.format("Cannot construct %s from message of type %s",
					this.getClass().getSimpleName(), msg.type), msg);
		}
	}

	public String toString() {
		return "{id=" + id + ",type=\"" + type + "\"}";
	}
}
