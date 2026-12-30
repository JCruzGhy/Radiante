package com.g2806.radiante.client.render;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import com.g2806.radiante.client.render.CloudFaces.Side;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import java.util.Random;
import org.junit.jupiter.api.Test;

/** Whatever way the faces are joined, they have to cover what one a cell and side would, each part once. */
class CloudFacesTest {

    private static final int WHITE = 0xFFFFFFFF;

    /** As CloudRenderer reads its picture: the colour, and which sides have no cloud next to them, going round. */
    private static long[] cells(int width, int height, int[] colors) {
        long[] cells = new long[width * height];
        for (int z = 0; z < height; z++) {
            for (int x = 0; x < width; x++) {
                int color = colors[z * width + x];
                if (color == 0) {
                    continue;
                }
                long open = 0;
                open |= colors[Math.floorMod(z - 1, height) * width + x] == 0 ? 8 : 0;
                open |= colors[z * width + (x + 1) % width] == 0 ? 4 : 0;
                open |= colors[(z + 1) % height * width + x] == 0 ? 2 : 0;
                open |= colors[z * width + Math.floorMod(x - 1, width)] == 0 ? 1 : 0;
                cells[z * width + x] = (long) color << 4 | open;
            }
        }
        return cells;
    }

    private static int count(long[] cells, int width, int height, int size, boolean fancy) {
        Map<String, Integer> covered = new HashMap<>();
        int[] faces = new int[1];
        for (int fromZ = 0; fromZ < height; fromZ += size) {
            for (int fromX = 0; fromX < width; fromX += size) {
                int tileX = fromX;
                int tileZ = fromZ;
                CloudFaces.forEach(cells, width, height, fromX, fromZ, size, fancy, (side, x, z, sizeX, sizeZ, color) -> {
                    faces[0]++;
                    for (int dz = 0; dz < sizeZ; dz++) {
                        for (int dx = 0; dx < sizeX; dx++) {
                            String key = side + " " + (tileX + x + dx) + " " + (tileZ + z + dz) + " " + color;
                            covered.merge(key, 1, Integer::sum);
                        }
                    }
                });
            }
        }
        Map<String, Integer> expected = new HashMap<>();
        for (int z = 0; z < height; z++) {
            for (int x = 0; x < width; x++) {
                long cell = cells[z * width + x];
                if (cell == 0L) {
                    continue;
                }
                List<Side> sides = new ArrayList<>(List.of(Side.DOWN));
                if (fancy) {
                    sides.add(Side.UP);
                    if ((cell & 8) != 0) {
                        sides.add(Side.NORTH);
                    }
                    if ((cell & 4) != 0) {
                        sides.add(Side.EAST);
                    }
                    if ((cell & 2) != 0) {
                        sides.add(Side.SOUTH);
                    }
                    if ((cell & 1) != 0) {
                        sides.add(Side.WEST);
                    }
                }
                for (Side side : sides) {
                    expected.put(side + " " + x + " " + z + " " + (int) (cell >> 4), 1);
                }
            }
        }
        assertEquals(expected, covered);
        return faces[0];
    }

    @Test
    void aCloudOfOneColourIsOneBox() {
        int[] colors = new int[64];
        for (int z = 2; z < 5; z++) {
            for (int x = 1; x < 6; x++) {
                colors[z * 8 + x] = WHITE;
            }
        }
        assertEquals(6, count(cells(8, 8, colors), 8, 8, 8, true));
        assertEquals(1, count(cells(8, 8, colors), 8, 8, 8, false));
    }

    @Test
    void anotherColourIsAnotherFace() {
        int[] colors = new int[64];
        colors[9] = WHITE;
        colors[10] = 0xFF808080;
        // Two tops, two undersides, two norths, two souths, and one wall at each end.
        assertEquals(10, count(cells(8, 8, colors), 8, 8, 8, true));
    }

    @Test
    void anySkyIsCoveredWithoutGapsOrOverlaps() {
        Random random = new Random(7L);
        for (int round = 0; round < 50; round++) {
            int width = 5 + random.nextInt(30);
            int height = 5 + random.nextInt(30);
            int[] colors = new int[width * height];
            for (int i = 0; i < colors.length; i++) {
                colors[i] = random.nextInt(3) == 0 ? 0 : random.nextInt(8) == 0 ? 0xFFC0C0C0 : WHITE;
            }
            count(cells(width, height, colors), width, height, 8, round % 2 == 0);
        }
    }

    @Test
    void duskChangesTheColourInFewSteps() {
        // From white to the night's dark blue, as vanilla darkens them.
        List<Integer> hues = new ArrayList<>(List.of(WHITE));
        for (int i = 0; i <= 1000; i++) {
            float night = i / 1000.0f;
            int red = Math.round(255 - night * (255 - 25));
            int blue = Math.round(255 - night * (255 - 38));
            int hue = CloudGeometry.hueOf(0xFF000000 | red << 16 | red << 8 | blue, hues.getLast());
            if (hues.getLast() != hue) {
                hues.add(hue);
            }
        }
        assertTrue(hues.size() <= 9, hues.size() + " steps");
        // Two thirds of the blue.
        assertEquals(170, hues.getLast() >> 16 & 0xFF, 12);
        assertEquals(255, hues.getLast() & 0xFF);
    }
}
