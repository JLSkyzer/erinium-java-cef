// Copyright (c) 2014 The Chromium Embedded Framework Authors. All rights
// reserved. Use of this source code is governed by a BSD-style license that
// can be found in the LICENSE file.

#ifndef JCEF_NATIVE_AUDIO_HANDLER_H_
#define JCEF_NATIVE_AUDIO_HANDLER_H_
#pragma once

#include <jni.h>
#include <mutex>
#include <unordered_map>

#include "include/cef_audio_handler.h"

#include "jni_scoped_helpers.h"

// https://github.com/chromiumembedded/cef/blob/master/include/cef_audio_handler.h
// AudioHandler implementation.
class AudioHandler : public CefAudioHandler {
 public:
  AudioHandler(JNIEnv* env, jobject handler);

  // CefAudioHandler methods:
  bool GetAudioParameters(CefRefPtr<CefBrowser> browser,
                         CefAudioParameters& params) override;
  void OnAudioStreamStarted(CefRefPtr<CefBrowser> browser,
                     const CefAudioParameters& params, int channels) override;
  void OnAudioStreamPacket(CefRefPtr<CefBrowser> browser, const float** data, int frames, int64_t pts) override;
  void OnAudioStreamStopped(CefRefPtr<CefBrowser> browser) override;
  void OnAudioStreamError(CefRefPtr<CefBrowser> browser, const CefString& text) override;

 protected:
  ScopedJNIObjectGlobal handle_;
  std::mutex stream_mutex_;
  std::unordered_map<int,int> stream_channels_;

  // Include the default reference counting implementation.
  IMPLEMENT_REFCOUNTING(AudioHandler);
};

#endif  // JCEF_NATIVE_AUDIO_HANDLER_H_
