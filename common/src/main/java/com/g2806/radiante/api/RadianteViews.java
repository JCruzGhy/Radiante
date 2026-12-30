package com.g2806.radiante.api;

import com.g2806.radiante.client.view.NativeViews;
import com.g2806.radiante.client.view.PerView;
import java.util.BitSet;

/**
 * Several cameras in one game, each drawn in every frame: a split screen. Radiante keeps a lot from one frame to the
 * next, and all of it belongs to one camera. Drawn with the same memory, every camera undid the others'.
 *
 * <p>A mod that draws the world more than once a frame makes a view for each camera but the first, and selects the one
 * it is about to draw. The main view is Minecraft's own camera, and a game that never calls this has no other. Whatever
 * is told of the world, such as a block that changed, also goes to the view that is selected.
 *
 * <p>Only to be called on the render thread, and never while a view is being drawn.
 */
public final class RadianteViews {

    /** Minecraft's own camera. It is always there. */
    public static final int MAIN = 0;

    private static final BitSet OPEN = new BitSet();
    private static int current = MAIN;

    static {
        OPEN.set(MAIN);
    }

    private RadianteViews() {
    }

    /** Makes a view, which knows nothing yet. It is not selected. The number of a closed view is given out again. */
    public static int create() {
        int view = OPEN.nextClearBit(MAIN);
        NativeViews.open(view);
        OPEN.set(view);
        NativeViews.onSplitChanged();
        return view;
    }

    /** From here on this is the view that is drawn. */
    public static void select(int view) {
        requireOpen(view);
        current = view;
        NativeViews.select(view);
    }

    /** The view that is drawn now. */
    public static int current() {
        return current;
    }

    /** Whether there is a view besides the main one. What works on one camera for the whole window is off meanwhile. */
    public static boolean isSplit() {
        return OPEN.cardinality() > 1;
    }

    /** Forgets a view and frees what it kept. The main one is selected if this one was. */
    public static void close(int view) {
        requireOpen(view);
        if (view == MAIN) {
            throw new IllegalArgumentException("the main view cannot be closed");
        }
        int next = current == view ? MAIN : current;
        select(view);
        PerView.release(view);
        select(next);
        OPEN.clear(view);
        NativeViews.close(view);
        NativeViews.onSplitChanged();
    }

    private static void requireOpen(int view) {
        if (view < MAIN || !OPEN.get(view)) {
            throw new IllegalArgumentException("no view " + view + " is open");
        }
    }
}
