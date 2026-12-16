// Copyright (c) 2014 The Chromium Embedded Framework Authors. All rights
// reserved. Use of this source code is governed by a BSD-style license that
// can be found in the LICENSE file.

#include "life_span_handler.h"

#include "client_handler.h"
#include "jni_util.h"
#include "util.h"

LifeSpanHandler::LifeSpanHandler(JNIEnv* env, jobject handler)
    : handle_(env, handler) {}

// TODO(JCEF): Expose all parameters.
bool LifeSpanHandler::OnBeforePopup(
    CefRefPtr<CefBrowser> browser,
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

    JNIEnv* env = GetJNIEnv();
    if (env == nullptr || handle_ == nullptr) return false;

    jint jwidth  = (popupFeatures.widthSet  && popupFeatures.width  > 0)
                       ? popupFeatures.width  : 900;
    jint jheight = (popupFeatures.heightSet && popupFeatures.height > 0)
                       ? popupFeatures.height : 650;

    jclass cls = env->GetObjectClass(handle_);
    if (cls == nullptr) return false;

    jmethodID mid = env->GetMethodID(
        cls,
        "onBeforePopupWindow",
        "(Lorg/cef/browser/CefBrowser;"
        "Lorg/cef/browser/CefFrame;"
        "Ljava/lang/String;"
        "Ljava/lang/String;II)J");
    env->DeleteLocalRef(cls);

    if (mid == nullptr) {
        fprintf(stderr, "JCEF: onBeforePopupWindow not found\n");
        return false;
    }

    jlong nativeHandle = env->CallLongMethod(
        handle_, mid, jbrowser.get(), jframe.get(),
        jtargetUrl.get(), jtargetFrameName.get(), jwidth, jheight);

    if (env->ExceptionCheck()) {
        env->ExceptionDescribe();
        env->ExceptionClear();
        return false;
    }

    if (nativeHandle == 0) {
        fprintf(stderr, "JCEF: onBeforePopupWindow returned 0 handle\n");
        return false;
    }

#if defined(OS_LINUX)
    const char* wayland    = getenv("WAYLAND_DISPLAY");
    const char* xdgSession = getenv("XDG_SESSION_TYPE");
    if ((wayland && wayland[0] != '\0') ||
        (xdgSession && strcmp(xdgSession, "wayland") == 0)) {
        fprintf(stderr,
                "JCEF: Wayland detected; SetAsChild may fail. "
                "Force X11 backend (GDK_BACKEND=x11).\n");
    }
#endif

    CefRect rect(0, 0, jwidth, jheight);
    windowInfo.SetAsChild(static_cast<CefWindowHandle>(nativeHandle), rect);

    if (no_javascript_access) *no_javascript_access = false;
    return false;
}

void LifeSpanHandler::OnAfterCreated(CefRefPtr<CefBrowser> browser) {
    // ... существующий код ...

    JNIEnv* env = GetJNIEnv();
    if (env == nullptr || handle_ == nullptr) return;

    jclass cls = env->GetObjectClass(handle_);
    if (cls == nullptr) return;

    jmethodID mid = env->GetMethodID(
        cls, "onAfterCreatedPopup",
        "(Lorg/cef/browser/CefBrowser;J)V");

    if (mid != nullptr) {
        CefWindowHandle nativeWindow = browser->GetHost()->GetWindowHandle();
        env->CallVoidMethod(handle_, mid, jbrowser.get(),
                            static_cast<jlong>(nativeWindow));
    }

    env->DeleteLocalRef(cls);

    if (env->ExceptionCheck()) {
        env->ExceptionDescribe();
        env->ExceptionClear();
    }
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
