// Copyright (c) 2014 The Chromium Embedded Framework Authors. All rights
// reserved. Use of this source code is governed by a BSD-style license that
// can be found in the LICENSE file.

package org.cef.browser;

import org.cef.CefBrowserSettings;
import org.cef.CefClient;

/**
 * Creates a new instance of CefBrowser according the passed values
 */
public class CefBrowserFactory {
    public static CefBrowser create(CefClient client, String url, boolean isOffscreenRendered,
            boolean isTransparent, CefRequestContext context, CefBrowserSettings settings) {
        if (isOffscreenRendered)
            return new CefBrowserOsr(client, url, isTransparent, context, settings);
        return new CefBrowserWr(client, url, context, settings);
    }

    /**
     * Creates a windowed browser whose native browser is created by CEF as a popup rather than by
     * {@code N_CreateBrowser}. The returned browser must be passed to
     * {@link org.cef.handler.CefPopupAction#hostIn(org.cef.browser.CefBrowser)} before the popup
     * handler returns. The native browser is bound from {@code LifeSpanHandler::OnAfterCreated}.
     */
    public static CefBrowser createPopup(
            CefClient client, String url, CefRequestContext context, CefBrowserSettings settings) {
        CefBrowserWr browser = new CefBrowserWr(client, url, context, settings);
        browser.setExternalCreation(true);
        return browser;
    }
}
