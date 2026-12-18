// Copyright (c) 2026 The Chromium Embedded Framework Authors. All rights
// reserved. Use of this source code is governed by a BSD-style license that
// can be found in the LICENSE file.

package org.cef.handler;

/**
 * Describes a pending popup browser request. Passed to
 * {@link CefLifeSpanHandler#onBeforePopup(org.cef.browser.CefBrowser,
 * org.cef.browser.CefFrame, CefPopupFeatures)}. Instances are created by the
 * native code and are immutable.
 */
public class CefPopupFeatures {
    private final int popupId_;
    private final String targetUrl_;
    private final String targetFrameName_;
    private final int targetDisposition_;
    private final boolean userGesture_;
    private final int x_;
    private final int y_;
    private final int width_;
    private final int height_;

    public CefPopupFeatures(int popupId, String targetUrl, String targetFrameName,
            int targetDisposition, boolean userGesture, int x, int y, int width, int height) {
        popupId_ = popupId;
        targetUrl_ = targetUrl;
        targetFrameName_ = targetFrameName;
        targetDisposition_ = targetDisposition;
        userGesture_ = userGesture;
        x_ = x;
        y_ = y;
        width_ = width;
        height_ = height;
    }

    /**
     * Unique identifier of the popup in the context of the opener browser.
     */
    public int getPopupId() {
        return popupId_;
    }

    /**
     * Requested URL, or an empty string if none was specified.
     */
    public String getTargetUrl() {
        return targetUrl_;
    }

    /**
     * Requested frame name, or an empty string if none was specified.
     */
    public String getTargetFrameName() {
        return targetFrameName_;
    }

    /**
     * The window open disposition the user intended (for example a new tab or a new window).
     */
    public int getTargetDisposition() {
        return targetDisposition_;
    }

    /**
     * True if the popup was opened via an explicit user gesture.
     */
    public boolean isUserGesture() {
        return userGesture_;
    }

    /**
     * Requested x coordinate, or 0 if not specified.
     */
    public int getX() {
        return x_;
    }

    /**
     * Requested y coordinate, or 0 if not specified.
     */
    public int getY() {
        return y_;
    }

    /**
     * Requested width, or 0 if not specified.
     */
    public int getWidth() {
        return width_;
    }

    /**
     * Requested height, or 0 if not specified.
     */
    public int getHeight() {
        return height_;
    }
}
