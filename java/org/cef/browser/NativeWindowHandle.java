package org.cef.browser;

import java.awt.Window;
import java.lang.reflect.Method;

/**
 * Утилита для получения нативного дескриптора окна AWT.
 *
 * Возвращает:
 *   Windows  — HWND (long)
 *   Linux    — X11 Window ID (long), только для X11 (не Wayland)
 *   macOS    — NSView* (long)  (см. CefBrowserWindowMac в JCEF)
 *
 * ВАЖНО: для popup-окна CEF требуется именно X11 Window (Linux) / HWND (Windows),
 * а не Drawable/Pixmap, который может вернуться для Canvas.
 */
public final class NativeWindowHandle {

    private NativeWindowHandle() {}

    /**
     * Возвращает нативный дескриптор окна для AWT Window (JDialog, JFrame и т.п.).
     *
     * @param window AWT Window; должен быть уже отображён (setVisible(true)),
     *               иначе native peer может быть ещё не создан.
     * @return нативный дескриптор или 0 при ошибке.
     */
    public static long getWindowHandle(Window window) {
        if (window == null) return 0L;

        // Гарантируем создание native peer
        if (window.getPeer() == null) {
            window.addNotify();
        }

        String os = System.getProperty("os.name", "").toLowerCase();

        try {
            Object peer = window.getPeer();
            if (peer == null) return 0L;

            if (os.contains("win")) {
                // sun.awt.windows.WComponentPeer.getHWnd() -> long
                Method getHWnd = peer.getClass().getMethod("getHWnd");
                Object result = getHWnd.invoke(peer);
                return toLong(result);
            }

            if (os.contains("linux")) {
                // sun.awt.X11.XWindowPeer.getWindow() -> XWindow
                // sun.awt.X11.XWindow.getWindow()       -> X11 Window ID (long/int)
                Method getWindow = peer.getClass().getMethod("getWindow");
                Object xwindow = getWindow.invoke(peer);
                if (xwindow == null) return 0L;

                Method getXid = xwindow.getClass().getMethod("getWindow");
                Object xid = getXid.invoke(xwindow);
                return toLong(xid);
            }

            // macOS: см. org.cef.browser.CefBrowserWindowMac
            // (в JCEF уже есть реализация; при необходимости вызвать её здесь)

        } catch (Exception e) {
            e.printStackTrace();
        }
        return 0L;
    }

    /** Безопасное преобразование Integer/Long в long (избегает ClassCastException). */
    private static long toLong(Object value) {
        if (value instanceof Number) {
            return ((Number) value).longValue();
        }
        return 0L;
    }
}
