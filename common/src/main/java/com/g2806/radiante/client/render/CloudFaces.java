package com.g2806.radiante.client.render;

/**
 * The outside of the clouds in a square of their picture, in as few faces as it takes: cells side by side with the same
 * colour share one. Vanilla leaves out the faces the camera cannot see from where it is; a ray tracer also sees clouds
 * from reflections and shadow rays, from any angle, so all of them are here.
 */
final class CloudFaces {

    enum Side {
        UP(0, 1, 0), DOWN(0, -1, 0), NORTH(0, 0, -1), SOUTH(0, 0, 1), WEST(-1, 0, 0), EAST(1, 0, 0);

        final int x;
        final int y;
        final int z;

        Side(int x, int y, int z) {
            this.x = x;
            this.y = y;
            this.z = z;
        }
    }

    /** A face over sizeX x sizeZ cells from (x, z), in the square's own cells. */
    interface Output {
        void face(Side side, int x, int z, int sizeX, int sizeZ, int color);
    }

    // CloudRenderer.packCellData: whether there is no cloud next to a cell, on each side.
    private static final int WEST_OPEN = 1;
    private static final int SOUTH_OPEN = 1 << 1;
    private static final int EAST_OPEN = 1 << 2;
    private static final int NORTH_OPEN = 1 << 3;

    private CloudFaces() {
    }

    /** The square starts at (fromX, fromZ) and ends with the picture if that comes first. Not fancy: undersides only. */
    static void forEach(long[] cells, int width, int height, int fromX, int fromZ, int size, boolean fancy, Output out) {
        int sizeX = Math.min(size, width - fromX);
        int sizeZ = Math.min(size, height - fromZ);
        long[] square = new long[sizeX * sizeZ];
        for (int z = 0; z < sizeZ; z++) {
            System.arraycopy(cells, fromX + (fromZ + z) * width, square, z * sizeX, sizeX);
        }

        flat(square, sizeX, sizeZ, fancy, out);
        if (fancy) {
            walls(square, sizeX, sizeZ, NORTH_OPEN, Side.NORTH, true, out);
            walls(square, sizeX, sizeZ, SOUTH_OPEN, Side.SOUTH, true, out);
            walls(square, sizeX, sizeZ, WEST_OPEN, Side.WEST, false, out);
            walls(square, sizeX, sizeZ, EAST_OPEN, Side.EAST, false, out);
        }
    }

    /** The underside, and the top when there is one: as wide as it goes, then as deep as that width goes. */
    private static void flat(long[] cells, int sizeX, int sizeZ, boolean withTop, Output out) {
        boolean[] done = new boolean[cells.length];
        for (int z = 0; z < sizeZ; z++) {
            for (int x = 0; x < sizeX; x++) {
                long cell = cells[z * sizeX + x];
                if (cell == 0L || done[z * sizeX + x]) {
                    continue;
                }
                int color = colorOf(cell);
                int endX = x + 1;
                while (endX < sizeX && isFree(cells, done, z * sizeX + endX, color)) {
                    endX++;
                }
                int endZ = z + 1;
                while (endZ < sizeZ && isRowFree(cells, done, endZ * sizeX + x, endX - x, color)) {
                    endZ++;
                }
                for (int row = z; row < endZ; row++) {
                    java.util.Arrays.fill(done, row * sizeX + x, row * sizeX + endX, true);
                }
                out.face(Side.DOWN, x, z, endX - x, endZ - z, color);
                if (withTop) {
                    out.face(Side.UP, x, z, endX - x, endZ - z, color);
                }
            }
        }
    }

    private static boolean isRowFree(long[] cells, boolean[] done, int from, int count, int color) {
        for (int i = from; i < from + count; i++) {
            if (!isFree(cells, done, i, color)) {
                return false;
            }
        }
        return true;
    }

    private static boolean isFree(long[] cells, boolean[] done, int index, int color) {
        return cells[index] != 0L && !done[index] && colorOf(cells[index]) == color;
    }

    /** The walls of one side, each as long as it goes. */
    private static void walls(long[] cells, int sizeX, int sizeZ, int open, Side side, boolean alongX, Output out) {
        int lines = alongX ? sizeZ : sizeX;
        int length = alongX ? sizeX : sizeZ;
        for (int line = 0; line < lines; line++) {
            int start = -1;
            int color = 0;
            for (int i = 0; i <= length; i++) {
                long cell = i == length ? 0L : alongX ? cells[line * sizeX + i] : cells[i * sizeX + line];
                boolean wall = cell != 0L && (cell & open) != 0L;
                if (start >= 0 && (!wall || colorOf(cell) != color)) {
                    if (alongX) {
                        out.face(side, start, line, i - start, 1, color);
                    } else {
                        out.face(side, line, start, 1, i - start, color);
                    }
                    start = -1;
                }
                if (wall && start < 0) {
                    start = i;
                    color = colorOf(cell);
                }
            }
        }
    }

    private static int colorOf(long cell) {
        return (int) (cell >> 4);
    }
}
