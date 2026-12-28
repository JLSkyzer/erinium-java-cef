// Copyright (c) 2014 The Chromium Embedded Framework Authors. All rights
// reserved. Use of this source code is governed by a BSD-style license that
// can be found in the LICENSE file.

#include "message_router_handler.h"

#include "jni_util.h"
#include <map>
#include <mutex>
#include <utility>
#include <vector>

using CefQueryCallback = CefMessageRouterBrowserSide::Callback;
using QueryKey = std::pair<int, int64_t>;
struct QueryState;
struct MessageRouterQueryRegistry {
  std::mutex mutex;
  std::map<QueryKey, std::weak_ptr<QueryState>> entries;
};

// The Java object owns a small ref-counted wrapper, not the CEF router's
// callback directly. Cancel/terminal operations release the latter even if
// Java retains its wrapper. Never hold a mutex across a call to CEF.
struct QueryState {
  QueryState(CefRefPtr<CefQueryCallback> target, bool keep,
             std::shared_ptr<MessageRouterQueryRegistry> owner, QueryKey id)
      : callback(target), persistent(keep), registry(owner), key(id) {}
  CefRefPtr<CefQueryCallback> Take(bool terminal) {
    CefRefPtr<CefQueryCallback> result;
    {
      std::lock_guard<std::mutex> lock(mutex);
      result = callback;
      if (terminal) callback = nullptr;
    }
    if (terminal) {
      if (auto owner = registry.lock()) {
        std::lock_guard<std::mutex> lock(owner->mutex);
        auto it = owner->entries.find(key);
        if (it != owner->entries.end() && it->second.lock().get() == this)
          owner->entries.erase(it);
      }
    }
    return result;
  }
  void Invalidate() { Take(true); }
  std::mutex mutex;
  CefRefPtr<CefQueryCallback> callback;
  const bool persistent;
  const std::weak_ptr<MessageRouterQueryRegistry> registry;
  const QueryKey key;
};

namespace {
class TrackedQueryCallback final : public CefQueryCallback {
 public:
  explicit TrackedQueryCallback(std::shared_ptr<QueryState> state)
      : state_(std::move(state)) {}
  void Success(const CefString& response) override {
    auto callback = state_->Take(!state_->persistent);
    if (callback) callback->Success(response);
  }
  void Failure(int error_code, const CefString& message) override {
    auto callback = state_->Take(true);
    if (callback) callback->Failure(error_code, message);
  }
 private:
  std::shared_ptr<QueryState> state_;
  IMPLEMENT_REFCOUNTING(TrackedQueryCallback);
};

// JNI CefQueryCallback object.
class ScopedJNIQueryCallback : public ScopedJNIObject<CefQueryCallback> {
 public:
  ScopedJNIQueryCallback(JNIEnv* env, CefRefPtr<CefQueryCallback> obj)
      : ScopedJNIObject<CefQueryCallback>(env,
                                          obj,
                                          "org/cef/callback/CefQueryCallback_N",
                                          "CefQueryCallback") {}
};

}  // namespace

MessageRouterHandler::MessageRouterHandler(JNIEnv* env, jobject handler)
    : handle_(env, handler), queries_(std::make_shared<MessageRouterQueryRegistry>()) {}

MessageRouterHandler::~MessageRouterHandler() {
  std::vector<std::shared_ptr<QueryState>> active;
  {
    std::lock_guard<std::mutex> lock(queries_->mutex);
    for (const auto& entry : queries_->entries) {
      if (auto state = entry.second.lock()) active.push_back(std::move(state));
    }
    queries_->entries.clear();
  }
  for (const auto& state : active) state->Invalidate();
}

bool MessageRouterHandler::OnQuery(
    CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame,
    int64_t query_id,
    const CefString& request,
    bool persistent,
    CefRefPtr<CefMessageRouterBrowserSide::Callback> callback) {
  ScopedJNIEnv env;
  if (!env)
    return false;

  ScopedJNIBrowser jbrowser(env, browser);
  ScopedJNIFrame jframe(env, frame);
  jframe.SetTemporary();
  ScopedJNIString jrequest(env, request);
  if (!browser || !callback) return false;
  const QueryKey key(browser->GetIdentifier(), query_id);
  auto state = std::make_shared<QueryState>(callback, persistent, queries_, key);
  {
    std::lock_guard<std::mutex> lock(queries_->mutex);
    auto previous = queries_->entries.find(key);
    if (previous != queries_->entries.end() && !previous->second.expired())
      return false;
    queries_->entries[key] = state;
  }
  CefRefPtr<CefQueryCallback> tracked = new TrackedQueryCallback(state);
  ScopedJNIQueryCallback jcallback(env, tracked);
  if (!jcallback.get()) { state->Invalidate(); return false; }
  JNI_CALL_VOID_METHOD(env, jcallback.get(), "configurePersistent", "(Z)V",
                       persistent ? JNI_TRUE : JNI_FALSE);

  jboolean jresult = JNI_FALSE;

  JNI_CALL_METHOD(env, handle_, "onQuery",
                  "(Lorg/cef/browser/CefBrowser;Lorg/cef/browser/"
                  "CefFrame;JLjava/lang/String;ZLorg/cef/"
                  "callback/CefQueryCallback;)Z",
                  Boolean, jresult, jbrowser.get(), jframe.get(),
                  (jlong)query_id, jrequest.get(),
                  persistent ? JNI_TRUE : JNI_FALSE, jcallback.get());

  if (jresult == JNI_FALSE) {
    state->Invalidate();
    // Serialized with Java success/failure, including a callback submitted
    // by a worker before the handler returned false.
    JNI_CALL_VOID_METHOD(env, jcallback.get(), "discard", "()V");
  }

  return jresult != JNI_FALSE;
}

void MessageRouterHandler::OnQueryCanceled(CefRefPtr<CefBrowser> browser,
                                           CefRefPtr<CefFrame> frame,
                                           int64_t query_id) {
  if (browser) {
    std::shared_ptr<QueryState> state;
    {
      std::lock_guard<std::mutex> lock(queries_->mutex);
      auto it = queries_->entries.find(QueryKey(browser->GetIdentifier(), query_id));
      if (it != queries_->entries.end()) {
        state = it->second.lock();
        queries_->entries.erase(it);
      }
    }
    if (state) state->Invalidate();
  }
  ScopedJNIEnv env;
  if (!env)
    return;

  ScopedJNIBrowser jbrowser(env, browser);
  ScopedJNIFrame jframe(env, frame);
  jframe.SetTemporary();

  JNI_CALL_VOID_METHOD(
      env, handle_, "onQueryCanceled",
      "(Lorg/cef/browser/CefBrowser;Lorg/cef/browser/CefFrame;J)V",
      jbrowser.get(), jframe.get(), (jlong)query_id);
}
