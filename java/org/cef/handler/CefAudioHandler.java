// Copyright (c) 2014 The Chromium Embedded Framework Authors. All rights
// reserved. Use of this source code is governed by a BSD-style license that
// can be found in the LICENSE file.

package org.cef.handler;

import org.cef.browser.CefBrowser;
import org.cef.misc.CefAudioParameters;

/**
 * Implement this interface to handle events related to audio playing.
 * Parameter/stop callbacks run on the UI thread; start/packet callbacks run on the audio thread.
 * Error callbacks may run on either thread. Do not block or touch game state from audio callbacks.
 */
public interface CefAudioHandler {
	boolean getAudioParameters(CefBrowser browser, CefAudioParameters params);
	
	void onAudioStreamStarted(CefBrowser browser, CefAudioParameters params, int channels);
	
	/** Legacy channel-zero callback; use interleaved for every native channel. */
	void onAudioStreamPacket(CefBrowser browser, float[] data, int frames, long pts);
	/** Frame-major PCM: data[f*channels+c], timestamp in epoch milliseconds, actual frames/channels.
	 * Legacy implementations still get their first channel, never a silently changed array layout. */
	default void onAudioStreamPacketInterleaved(CefBrowser browser,float[] data,int frames,int channels,long pts){
	    if(data==null||frames<=0||channels<1||channels>32||(long)frames*channels!=data.length)return;
	    if(channels==1){onAudioStreamPacket(browser,data,frames,pts);return;}
	    float[] first=new float[frames];for(int f=0;f<frames;f++)first[f]=data[f*channels];
	    onAudioStreamPacket(browser,first,frames,pts);
	}
	
	void onAudioStreamStopped(CefBrowser browser);
	
	void onAudioStreamError(CefBrowser browser, String text);
}
