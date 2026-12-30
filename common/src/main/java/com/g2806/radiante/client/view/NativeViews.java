package com.g2806.radiante.client.view;

import com.g2806.radiante.client.proxy.vulkan.RendererProxy;

/** The renderer's side of the views. Does nothing until the renderer runs: a game on OpenGL and the tests have none. */
public final class NativeViews {

    private static volatile boolean running;

    private NativeViews() {
    }

    /** The renderer started or is about to close. */
    public static void setRunning(boolean runs) {
        running = runs;
    }

    public static void open(int view) {
        if (running && !RendererProxy.openView(view)) {
            throw new IllegalStateException("the renderer could not open view " + view);
        }
    }

    /** For the calling thread alone. */
    public static void select(int view) {
        if (running) {
            RendererProxy.selectView(view);
        }
    }

    public static void close(int view) {
        if (running) {
            RendererProxy.closeView(view);
        }
    }
}
