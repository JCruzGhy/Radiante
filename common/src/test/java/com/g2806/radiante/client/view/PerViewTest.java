package com.g2806.radiante.client.view;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertNotEquals;
import static org.junit.jupiter.api.Assertions.assertNotSame;
import static org.junit.jupiter.api.Assertions.assertSame;
import static org.junit.jupiter.api.Assertions.assertThrows;

import com.g2806.radiante.api.RadianteViews;
import java.util.ArrayList;
import java.util.List;
import org.junit.jupiter.api.Test;

class PerViewTest {

    @Test
    void everyViewKeepsItsOwn() {
        PerView<List<String>> kept = new PerView<>(ArrayList::new);
        List<String> main = kept.get();
        int guest = RadianteViews.create();
        try {
            RadianteViews.select(guest);
            List<String> theirs = kept.get();
            assertNotSame(main, theirs);
            assertSame(theirs, kept.get());
            RadianteViews.select(RadianteViews.MAIN);
            assertSame(main, kept.get());
        } finally {
            RadianteViews.close(guest);
        }
    }

    @Test
    void aClosedViewFreesWhatItHadAndTheNextStartsAnew() {
        List<List<String>> freed = new ArrayList<>();
        PerView<List<String>> kept = new PerView<>(ArrayList::new, freed::add);
        List<String> main = kept.get();
        int guest = RadianteViews.create();
        RadianteViews.select(guest);
        List<String> theirs = kept.get();
        RadianteViews.close(guest);
        assertEquals(1, freed.size());
        assertSame(theirs, freed.get(0));
        // Nobody is left drawing into the closed one.
        assertEquals(RadianteViews.MAIN, RadianteViews.current());
        assertSame(main, kept.get());

        int next = RadianteViews.create();
        try {
            assertEquals(guest, next);
            RadianteViews.select(next);
            assertNotSame(theirs, kept.get());
        } finally {
            RadianteViews.close(next);
        }
    }

    @Test
    void aViewThatNeverAskedHasNothingToFree() {
        List<Object> freed = new ArrayList<>();
        PerView<Object> kept = new PerView<>(Object::new, freed::add);
        kept.get();
        RadianteViews.close(RadianteViews.create());
        assertEquals(List.of(), freed);
    }

    @Test
    void onlyViewsThatAreOpenCanBeUsed() {
        int guest = RadianteViews.create();
        assertNotEquals(RadianteViews.MAIN, guest);
        RadianteViews.close(guest);
        assertThrows(IllegalArgumentException.class, () -> RadianteViews.select(guest));
        assertThrows(IllegalArgumentException.class, () -> RadianteViews.close(guest));
        assertThrows(IllegalArgumentException.class, () -> RadianteViews.close(RadianteViews.MAIN));
    }
}
