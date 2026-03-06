package edu.wisc.cs.wisdom.sdmbn.channel.proc;

import org.jboss.netty.channel.ChannelHandlerContext;
import org.jboss.netty.channel.ChannelStateEvent;
import org.jboss.netty.channel.ExceptionEvent;
import org.slf4j.Logger;
import org.slf4j.LoggerFactory;

import edu.wisc.cs.wisdom.sdmbn.channel.BaseChannelHandler;
import edu.wisc.cs.wisdom.sdmbn.core.SdmbnManager;

public class ProcCommandChannelHandler extends BaseChannelHandler{
	private static Logger log = LoggerFactory.getLogger("sdmbn." + ProcCommandChannelHandler.class.getSimpleName());

	public ProcCommandChannelHandler(SdmbnManager sdmbnManager) {
		super(sdmbnManager);
	}

	@Override
	public void channelConnected(ChannelHandlerContext ctx, ChannelStateEvent evt) {
		
		ProcCommandChannel channel = new ProcCommandChannel(ctx.getChannel(), this.sdmbnManager);
		ctx.setAttachment(channel);
		
	}
	
	@Override
	public void exceptionCaught(ChannelHandlerContext ctx, ExceptionEvent evt) 
	{
		log.error("Channel exception");
		evt.getCause().printStackTrace();
		evt.getChannel().close();
	}

}
