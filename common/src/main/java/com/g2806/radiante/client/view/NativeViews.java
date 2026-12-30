package com.g2806.radiante.client.view;

import com.g2806.radiante.api.RadianteViews;
import com.g2806.radiante.client.photo.PhotoMode;
import com.g2806.radiante.client.proxy.vulkan.RendererProxy;
import com.g2806.radiante.client.render.FrameGeneration;
import net.minecraft.client.Minecraft;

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

    /** A second camera came, or the last one but the main went. Generated frames and Photo Mode are for one alone. */
    public static void onSplitChanged() {
        if (!running) {
            return;
        }
        if (RadianteViews.isSplit() && PhotoMode.isActive()) {
            PhotoMode.leave(Minecraft.getInstance(), null);
        }
        FrameGeneration.pushGeneratedFrames();
    }
}
