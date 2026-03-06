//package edu.wisc.cs.wisdom.sdmbn.operation.proc;
//
//import edu.wisc.cs.wisdom.sdmbn.Middlebox;
//import edu.wisc.cs.wisdom.sdmbn.PerflowKey;
//import edu.wisc.cs.wisdom.sdmbn.channel.proc.ProcCommandChannel;
//import edu.wisc.cs.wisdom.sdmbn.json.MessageException;
//import edu.wisc.cs.wisdom.sdmbn.json.StatePerflowMessage;
//import edu.wisc.cs.wisdom.sdmbn.json.proc.DisableNewFlowsBufferingMessage;
//import edu.wisc.cs.wisdom.sdmbn.json.proc.EnableNewFlowsBufferingMessage;
//import edu.wisc.cs.wisdom.sdmbn.json.proc.StartBufferProcessingAckMessage;
//import edu.wisc.cs.wisdom.sdmbn.json.proc.StartBufferProcessingMessage;
//import edu.wisc.cs.wisdom.sdmbn.operation.IOperationManager;
//import edu.wisc.cs.wisdom.sdmbn.operation.Operation;
//
////for PROC
//public class ProcessBufferOperation extends Operation {
//	private Middlebox mb;
//	private PerflowKey key;
//
//	public ProcessBufferOperation(IOperationManager manager, Middlebox mb, PerflowKey key) {
//		super(manager);
//		this.mb = mb;
//		this.key = key;
//	}
//
//	public ProcessBufferOperation(IOperationManager manager, Middlebox mb) {
//		super(manager);
//		this.mb = mb;
//		this.key = key;
//	}
//
//	@Override
//	public int execute() {
//
//		
//		return 0;
//	}
//
//	
//}
