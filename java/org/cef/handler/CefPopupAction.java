// Copyright (c) 2026 The Chromium Embedded Framework Authors. All rights
// reserved. Use of this source code is governed by a BSD-style license that
// can be found in the LICENSE file.

package org.cef.handler;

import org.cef.browser.CefBrowser;

/**
 * Outcome returned from {@link CefLifeSpanHandler#onBeforePopup(org.cef.browser.CefBrowser,
 * org.cef.browser.CefFrame, CefPopupFeatures)}.
 */
public class CefPopupAction {
    /**
     * Requested popup handling.
     */
    public enum Mode {
        /** Cancel popup creation (equivalent to the legacy {@code true} return value). */
        CANCEL,
        /** Let CEF create the popup browser as it normally would (legacy {@code false}). */
        CREATE_DEFAULT,
        /** Let CEF create the popup but host it in the UI component of the given browser. */
        HOST
    }

    private final Mode mode_;
    private final CefBrowser hostBrowser_;

    private CefPopupAction(Mode mode, CefBrowser hostBrowser) {
        mode_ = mode;
        hostBrowser_ = hostBrowser;
    }

    /**
     * Cancel creation of the popup browser.
     */
    public static CefPopupAction cancel() {
        return new CefPopupAction(Mode.CANCEL, null);
    }

    /**
     * Allow CEF to create the popup browser in its own top-level window.
     */
    public static CefPopupAction createDefaultPopup() {
        return new CefPopupAction(Mode.CREATE_DEFAULT, null);
    }

    /**
     * Request that CEF create the popup on its internal popup path (which preserves the
     * JavaScript {@code window.opener} relationship) but host it inside the UI component
     * of |browser|. |browser| must have been created with
     * {@link org.cef.CefClient#createPopupBrowser}.
     *
     * @param browser the windowed browser used to host the popup; must not be null.
     */
    public static CefPopupAction hostIn(CefBrowser browser) {
        if (browser == null) throw new NullPointerException("browser");
        return new CefPopupAction(Mode.HOST, browser);
    }

    public Mode getMode() {
        return mode_;
    }

    /**
     * The hosting browser for {@link Mode#HOST}, otherwise null.
     */
    public CefBrowser getHostBrowser() {
        return hostBrowser_;
    }

    public boolean isCancel() {
        return mode_ == Mode.CANCEL;
    }

    public boolean isCreateDefault() {
        return mode_ == Mode.CREATE_DEFAULT;
    }

    public boolean isHostIn() {
        return mode_ == Mode.HOST;
    }
}
