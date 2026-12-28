// Copyright (c) 2014 The Chromium Embedded Framework Authors. All rights
// reserved. Use of this source code is governed by a BSD-style license that
// can be found in the LICENSE file.

package org.cef.callback;

class CefQueryCallback_N extends CefNativeAdapter implements CefQueryCallback {
    private boolean persistent;
    CefQueryCallback_N() {}

    // Native setup occurs before the callback is exposed to the handler.
    private synchronized void configurePersistent(boolean value) { persistent = value; }
    private synchronized void discard() { N_Discard(getNativeRef(null)); }

    @Override
    protected void finalize() throws Throwable {
        failure(-1, "Unexpected call to CefQueryCallback_N::finalize()");
        super.finalize();
    }

    @Override
    public synchronized void success(String response) {
        try {
            long ref = getNativeRef(null);
            if (ref == 0) return;
            if (persistent) N_SuccessPersistent(ref, response);
            else N_Success(ref, response);
        } catch (UnsatisfiedLinkError ule) {
            ule.printStackTrace();
        }
    }

    @Override
    public synchronized void failure(int error_code, String error_message) {
        try {
            N_Failure(getNativeRef(null), error_code, error_message);
        } catch (UnsatisfiedLinkError ule) {
            ule.printStackTrace();
        }
    }

    private final native void N_Success(long self, String response);
    private final native void N_SuccessPersistent(long self, String response);
    private final native void N_Discard(long self);
    private final native void N_Failure(long self, int error_code, String error_message);
}
