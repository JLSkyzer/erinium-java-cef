// Copyright (c) 2014 The Chromium Embedded Framework Authors. All rights
// reserved. Use of this source code is governed by a BSD-style license that
// can be found in the LICENSE file.

#include "audio_handler.h"
#include "jni_util.h"
#include <new>
#include <memory>

AudioHandler::AudioHandler(JNIEnv* env, jobject handler)
    : handle_(env, handler) {}

// Use the caller's local JNI frame. Copying ScopedJNIEnv would pop that
// frame (and potentially detach the audio thread) twice.
static jobject jniParams(JNIEnv* env, const CefAudioParameters& params) {
  jclass layout_class=env->FindClass("org/cef/misc/CefChannelLayout");
  if (!layout_class) return nullptr;
  jmethodID lookup=env->GetStaticMethodID(layout_class,"forId","(I)Lorg/cef/misc/CefChannelLayout;");
  if (!lookup) return nullptr;
  jobject layout=env->CallStaticObjectMethod(layout_class,lookup,static_cast<jint>(params.channel_layout));
  if (!layout || env->ExceptionCheck()) return nullptr;
  jclass params_class=env->FindClass("org/cef/misc/CefAudioParameters");
  if (!params_class) return nullptr;
  jmethodID ctor=env->GetMethodID(params_class,"<init>","(Lorg/cef/misc/CefChannelLayout;II)V");
  if (!ctor) return nullptr;
  return env->NewObject(params_class,ctor,layout,params.sample_rate,params.frames_per_buffer);
}

bool AudioHandler::GetAudioParameters(CefRefPtr<CefBrowser> browser,CefAudioParameters& params) {
  ScopedJNIEnv env;
  if (!env || !browser) return false;
  ScopedJNIBrowser jbrowser(env,browser);
  ScopedJNIObjectLocal jparams(env,jniParams(env.get(),params));
  if (!jparams || !jbrowser) return false;
  jboolean result=JNI_FALSE;
  JNI_CALL_METHOD(env,handle_,"getAudioParameters",
      "(Lorg/cef/browser/CefBrowser;Lorg/cef/misc/CefAudioParameters;)Z",Boolean,
      result,jbrowser.get(),jparams.get());
  return result!=JNI_FALSE;
}

void AudioHandler::OnAudioStreamStarted(CefRefPtr<CefBrowser> browser,
                                       const CefAudioParameters& params,int channels) {
  if (!browser) return;
  bool admitted=false;
  {
    std::lock_guard<std::mutex> lock(stream_mutex_);
    auto key=browser->GetIdentifier();
    if (channels>=1 && channels<=32 && params.sample_rate>0 && params.sample_rate<=384000 &&
        (stream_channels_.size()<128 || stream_channels_.count(key)>0)) {
      stream_channels_[key]=channels;admitted=true;
    } else stream_channels_.erase(key);
  }
  if (!admitted) {OnAudioStreamError(browser,CefString("Unsupported or over-budget audio stream"));return;}
  ScopedJNIEnv env;
  if (!env) return;
  ScopedJNIBrowser jbrowser(env,browser);
  ScopedJNIObjectLocal jparams(env,jniParams(env.get(),params));
  if (!jparams || !jbrowser) return;
  JNI_CALL_VOID_METHOD(env,handle_,"onAudioStreamStarted",
      "(Lorg/cef/browser/CefBrowser;Lorg/cef/misc/CefAudioParameters;I)V",
      jbrowser.get(),jparams.get(),channels);
}

void AudioHandler::OnAudioStreamPacket(CefRefPtr<CefBrowser> browser,const float** data,int frames,int64_t pts) {
  if (!browser || !data || frames<=0) return;
  int channels=0;
  {
    std::lock_guard<std::mutex> lock(stream_mutex_);
    auto it=stream_channels_.find(browser->GetIdentifier());
    if (it==stream_channels_.end()) return;
    channels=it->second;
  }
  if (channels<=0 || frames>262144/channels) return;
  for (int c=0;c<channels;c++) if (!data[c]) return;
  // CEF delivers planar floats. Preserve every channel in frame-major order.
  // RAII releases the temporary on all paths; no malloc survives the callback.
  const jsize count=static_cast<jsize>(frames*channels);
  std::unique_ptr<jfloat[]> pcm(new (std::nothrow) jfloat[static_cast<size_t>(count)]);
  if (!pcm) {OnAudioStreamError(browser,CefString("Audio packet allocation failed"));return;}
  for (int f=0;f<frames;f++) for (int c=0;c<channels;c++) pcm[f*channels+c]=data[c][f];
  ScopedJNIEnv env;
  if (!env) return;
  ScopedJNIBrowser jbrowser(env,browser);
  if (!jbrowser) return;
  auto array=env->NewFloatArray(count);
  if (!array) return;
  env->SetFloatArrayRegion(array,0,count,pcm.get());
  if (!env->ExceptionCheck()) {
    JNI_CALL_VOID_METHOD(env,handle_,"onAudioStreamPacketInterleaved",
        "(Lorg/cef/browser/CefBrowser;[FIIJ)V",
        jbrowser.get(),array,frames,channels,static_cast<jlong>(pts));
  }
  env->DeleteLocalRef(array);
}

void AudioHandler::OnAudioStreamStopped(CefRefPtr<CefBrowser> browser) {
  if (!browser) return;
  {std::lock_guard<std::mutex> lock(stream_mutex_);stream_channels_.erase(browser->GetIdentifier());}
  ScopedJNIEnv env;
  if (!env) return;
  ScopedJNIBrowser jbrowser(env,browser);
  if (!jbrowser) return;
  JNI_CALL_VOID_METHOD(env,handle_,"onAudioStreamStopped",
      "(Lorg/cef/browser/CefBrowser;)V",jbrowser.get());
}
void AudioHandler::OnAudioStreamError(CefRefPtr<CefBrowser> browser,const CefString& text) {
  if (!browser) return;
  {std::lock_guard<std::mutex> lock(stream_mutex_);stream_channels_.erase(browser->GetIdentifier());}
  ScopedJNIEnv env;
  if (!env) return;
  ScopedJNIBrowser jbrowser(env,browser);
  if (!jbrowser) return;
  ScopedJNIString jtext(env,text);
  JNI_CALL_VOID_METHOD(env,handle_,"onAudioStreamError",
      "(Lorg/cef/browser/CefBrowser;Ljava/lang/String;)V",jbrowser.get(),jtext.get());
}
