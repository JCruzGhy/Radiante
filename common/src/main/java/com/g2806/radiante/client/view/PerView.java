package com.g2806.radiante.client.view;

import com.g2806.radiante.api.RadianteViews;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.function.Consumer;
import java.util.function.Supplier;

/**
 * Something every view has one of ({@link RadianteViews}), such as what was kept from its last frame. A view's own is
 * made the first time it is asked for while that view is selected.
 */
public final class PerView<T> {

    /** Every one there is, for a view that closes. They are made with their classes and stay. */
    private static final List<PerView<?>> ALL = new ArrayList<>();

    private final Supplier<T> maker;
    private final Consumer<T> release;
    /** By view, with null for one that has not asked yet. */
    private final List<T> values = new ArrayList<>();

    public PerView(Supplier<T> maker) {
        this(maker, value -> { });
    }

    /** {@code release} frees what a value holds outside Java's memory, when its view closes. */
    public PerView(Supplier<T> maker, Consumer<T> release) {
        this.maker = maker;
        this.release = release;
        ALL.add(this);
    }

    /** The selected view's. */
    public T get() {
        int view = RadianteViews.current();
        while (this.values.size() <= view) {
            this.values.add(null);
        }
        T value = this.values.get(view);
        if (value == null) {
            value = this.maker.get();
            this.values.set(view, value);
        }
        return value;
    }

    /** The selected view's, or null when it has not asked for it. */
    public T getIfMade() {
        int view = RadianteViews.current();
        return view < this.values.size() ? this.values.get(view) : null;
    }

    /** Runs {@code action} on every view's. */
    public void forEach(Consumer<T> action) {
        this.values.stream().filter(Objects::nonNull).forEach(action);
    }

    /** Frees every view's. One that is asked for again starts anew. */
    public void releaseAll() {
        for (int view = 0; view < this.values.size(); view++) {
            NativeViews.select(view);
            drop(view);
        }
        NativeViews.select(RadianteViews.current());
    }

    /** A view closed: what it had goes, and the next with its number starts anew. */
    public static void release(int view) {
        ALL.forEach(each -> each.drop(view));
    }

    private void drop(int view) {
        T value = view < this.values.size() ? this.values.set(view, null) : null;
        if (value != null) {
            this.release.accept(value);
        }
    }
}
