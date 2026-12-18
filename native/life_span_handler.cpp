// Copyright (c) 2014 The Chromium Embedded Framework Authors. All rights
// reserved. Use of this source code is governed by a BSD-style license that
// can be found in the LICENSE file.

#include "life_span_handler.h"

#include "client_handler.h"
#include "jni_util.h"
#include "util.h"

LifeSpanHandler::LifeSpanHandler(JNIEnv* env, jobject handler)
    : handle_(env, handler) {}

LifeSpanHandler::~LifeSpanHandler() {
  if (pending_popups_.empty())
    return;

  ScopedJNIEnv env;
  if (!env)
    return;

  for (const auto& pending : pending_popups_) {
    env->DeleteGlobalRef(pending.jbrowser);
  }
  pending_popups_.clear();
}

// TODO(JCEF): Expose all parameters.
bool LifeSpanHandler::OnBeforePopup(CefRefPtr<CefBrowser> browser,
                                    CefRefPtr<CefFrame> frame,
                                    int popup_id,
                                    const CefString& target_url,
                                    const CefString& target_frame_name,
                                    WindowOpenDisposition target_disposition,
                                    bool user_gesture,
                                    const CefPopupFeatures& popupFeatures,
                                    CefWindowInfo& windowInfo,
                                    CefRefPtr<CefClient>& client,
                                    CefBrowserSettings& settings,
                                    CefRefPtr<CefDictionaryValue>& extra_info,
                                    bool* no_javascript_access) {
  if (browser->GetHost()->IsWindowRenderingDisabled()) {
    // Cancel popups in off-screen rendering mode.
    return true;
  }

  ScopedJNIEnv env;
  if (!env)
    return false;

  ScopedJNIBrowser jbrowser(env, browser);
  ScopedJNIFrame jframe(env, frame);
  jframe.SetTemporary();
  ScopedJNIString jtargetUrl(env, target_url);
  ScopedJNIString jtargetFrameName(env, target_frame_name);
  
  ScopedJNIObjectLocal jfeatures(
      env, NewJNIObject(
               env, "org/cef/handler/CefPopupFeatures",
               "(ILjava/lang/String;Ljava/lang/String;IZIIII)V", (jint)popup_id,
               jtargetUrl.get(), jtargetFrameName.get(), (jint)target_disposition,
               (user_gesture ? JNI_TRUE : JNI_FALSE), (jint)popupFeatures.x,
               (jint)popupFeatures.y, (jint)popupFeatures.width,
               (jint)popupFeatures.height));

  ScopedJNIObjectResult jaction(env);

  JNI_CALL_METHOD(env, handle_, "onBeforePopup",
                  "(Lorg/cef/browser/CefBrowser;Lorg/cef/browser/"
                  "CefFrame;Lorg/cef/handler/CefPopupFeatures;)"
                  "Lorg/cef/handler/CefPopupAction;",
                  Object, jaction, jbrowser.get(), jframe.get(), jfeatures.get());

  if (!jaction)
    return false;

  jboolean isHost = JNI_FALSE;
  JNI_CALL_METHOD(env, jaction, "isHostIn", "()Z", Boolean, isHost);
  jboolean isCancel = JNI_FALSE;
  JNI_CALL_METHOD(env, jaction, "isCancel", "()Z", Boolean, isCancel);

  if (!isHost)
    return (isCancel != JNI_FALSE);

  // The application asked CEF to host the popup inside an existing windowed
  // browser. Resolve the parent window and embed the popup there. The popup is
  // still created on CEF's internal popup path, so window.opener is preserved.
  ScopedJNIObjectResult jhost(env);
  JNI_CALL_METHOD(env, jaction, "getHostBrowser",
                  "()Lorg/cef/browser/CefBrowser;", Object, jhost);
  if (!jhost)
    return false;

  ScopedJNIObjectResult jcomponent(env);
  JNI_CALL_METHOD(env, jhost, "getNativeParentComponent",
                  "()Ljava/awt/Component;", Object, jcomponent);
  if (!jcomponent)
    return false;

  jint width = 0;
  jint height = 0;
  JNI_CALL_METHOD(env, jcomponent, "getWidth", "()I", Int, width);
  JNI_CALL_METHOD(env, jcomponent, "getHeight", "()I", Int, height);
  // The target component may not be laid out yet. CEF corrects the size later
  // via WasResized, so fall back to a reasonable size instead of aborting
  // hosting (which would open a separate popup window instead).
  if (width <= 0)
    width = 800;
  if (height <= 0)
    height = 600;

  CefRect rect(0, 0, width, height);
  CefWindowHandle parent = kNullWindowHandle;
#if defined(OS_WIN)
  parent = GetHwndOfCanvas(jcomponent.get(), env);
#elif defined(OS_LINUX)
  parent = (CefWindowHandle)GetDrawableOfCanvas(jcomponent.get(), env);
#else
  // Hosting a popup in an application component is not supported on this
  // platform yet. Fall back to the default popup window.
  return false;
#endif

  if (parent == kNullWindowHandle)
    return false;

  windowInfo.SetAsChild(parent, rect);
  windowInfo.runtime_style = CEF_RUNTIME_STYLE_ALLOY;

  // Hold a reference to the Java browser until OnAfterCreated binds it. The
  // reference is released in OnAfterCreated or OnBeforePopupAborted.
  jobject jhostGlobal = env->NewGlobalRef(jhost.get());
  if (!jhostGlobal)
    return false;

  PendingPopup pending;
  pending.opener_id = browser->GetIdentifier();
  pending.popup_id = popup_id;
  pending.jbrowser = jhostGlobal;
  pending_popups_.push_back(pending);
  
  // The popup browser is created by CEF, so the hosting browser must never
  // create its own native browser. Mark it before returning so that a queued
  // N_CreateBrowser is cancelled. This also covers browsers created with
  // CefClient.createBrowser instead of CefClient.createPopupBrowser.
  JNI_CALL_VOID_METHOD(env, jhost, "setExternalCreation", "(Z)V", JNI_TRUE);

  return false;
}
void LifeSpanHandler::OnBeforePopupAborted(CefRefPtr<CefBrowser> browser,
                                           int popup_id) {
  REQUIRE_UI_THREAD();
  ScopedJNIEnv env;
  if (!env)
    return;

  ScopedJNIBrowser jbrowser(env, browser);

  JNI_CALL_VOID_METHOD(env, handle_, "onBeforePopupAborted",
                       "(Lorg/cef/browser/CefBrowser;I)V", jbrowser.get(),
                       (jint)popup_id);

  // Release any pending host browser for this popup.
  const int opener_id = browser ? browser->GetIdentifier() : -1;
  for (auto it = pending_popups_.begin(); it != pending_popups_.end(); ++it) {
    if (it->opener_id == opener_id && it->popup_id == popup_id) {
      env->DeleteGlobalRef(it->jbrowser);
      pending_popups_.erase(it);
      break;
    }
  }
}

void LifeSpanHandler::OnAfterCreated(CefRefPtr<CefBrowser> browser) {
  ScopedJNIEnv env;
  if (!env)
    return;

  jobject jbrowser = nullptr;

  if (!jbrowsers_.empty()) {
    // Browser created by the application (see CefBrowser_N::create).
    jbrowser = jbrowsers_.front();
    jbrowsers_.pop_front();
  } else if (browser->IsPopup() && !pending_popups_.empty()) {
    // Popup hosted in an application-provided component (see OnBeforePopup).
    jbrowser = pending_popups_.front().jbrowser;
    pending_popups_.pop_front();
  }

  if (!jbrowser)
    return;

  util::AddCefBrowser(browser);


  CefRefPtr<ClientHandler> client =
      (ClientHandler*)browser->GetHost()->GetClient().get();
  client->OnAfterCreated();

  // Add a reference to |browser| that will be released in
  // LifeSpanHandler::OnBeforeClose.
  if (SetCefForJNIObject(env, jbrowser, browser.get(), "CefBrowser")) {
    JNI_CALL_VOID_METHOD(env, handle_, "onAfterCreated",
                         "(Lorg/cef/browser/CefBrowser;)V", jbrowser);
  }

  // Release the global ref added in CefBrowser_N::create.
  env->DeleteGlobalRef(jbrowser);
}

bool LifeSpanHandler::DoClose(CefRefPtr<CefBrowser> browser) {
  ScopedJNIEnv env;
  if (!env)
    return false;

  ScopedJNIBrowser jbrowser(env, browser);
  jboolean jreturn = JNI_FALSE;

  JNI_CALL_METHOD(env, handle_, "doClose", "(Lorg/cef/browser/CefBrowser;)Z",
                  Boolean, jreturn, jbrowser.get());

  return (jreturn != JNI_FALSE);
}

void LifeSpanHandler::OnBeforeClose(CefRefPtr<CefBrowser> browser) {
  REQUIRE_UI_THREAD();
  ScopedJNIEnv env;
  if (!env)
    return;

  ScopedJNIBrowser jbrowser(env, browser);

  JNI_CALL_VOID_METHOD(env, handle_, "onBeforeClose",
                       "(Lorg/cef/browser/CefBrowser;)V", jbrowser.get());

  // Clear the browser pointer member of the Java object. This will
  // release the browser reference that was added in
  // LifeSpanHandler::OnAfterCreated.
  SetCefForJNIObject<CefBrowser>(env, jbrowser, nullptr, "CefBrowser");

  CefRefPtr<ClientHandler> client =
      (ClientHandler*)browser->GetHost()->GetClient().get();
  client->OnBeforeClose(browser);
}

void LifeSpanHandler::OnAfterParentChanged(CefRefPtr<CefBrowser> browser) {
  REQUIRE_UI_THREAD();
  ScopedJNIEnv env;
  if (!env)
    return;

  ScopedJNIBrowser jbrowser(env, browser);

  JNI_CALL_VOID_METHOD(env, handle_, "onAfterParentChanged",
                       "(Lorg/cef/browser/CefBrowser;)V", jbrowser.get());
}

void LifeSpanHandler::registerJBrowser(jobject browser) {
  jbrowsers_.push_back(browser);
}

void LifeSpanHandler::unregisterJBrowser(jobject browser) {
  jbrowsers_.remove(browser);
}
