package com.g2806.radiante.client.render;

import com.g2806.radiante.api.RadianteViews;
import com.g2806.radiante.client.render.EntityManager.PendingEntity;
import com.g2806.radiante.client.render.EntityManager.PendingLayer;
import java.nio.ByteBuffer;
import java.util.Arrays;
import java.util.HashMap;
import java.util.List;
import java.util.Map;
import net.minecraft.client.CloudStatus;
import net.minecraft.client.renderer.CloudRenderer;
import net.minecraft.util.Mth;
import net.minecraft.world.phys.Vec3;
import org.lwjgl.system.MemoryUtil;

/**
 * Minecraft's own clouds as ray traced geometry: the same 12x4x12 cells, from the same clouds.png, drifting the same
 * way. Vanilla builds them on the GPU from a packed face list only its cloud shader can read, and draws them inside
 * the level render this renderer replaces.
 *
 * <p>The clouds are the same picture over and over, so it is cut into tiles that are built once and then only moved. As
 * one mesh around the camera they were built again whenever it crossed into another cell, some 30 ms every 12 blocks,
 * and in every tick of a sunset, as their colour was changing.
 */
final class CloudGeometry implements AutoCloseable {

    /** What the names of the tiles' meshes start with; see EntityUpload.contentNameAddress. */
    static final String NAME_PREFIX = "cl:";
    private static final float CELL_SIZE = 12.0f;
    /** Cells along a tile's side: large ones to have few of them, small ones where the clouds do not reach far. */
    private static final int LARGE_TILE = 32;
    private static final int SMALL_TILE = 8;
    private static final int SMALL_TILES_BELOW = 64;
    /** How many tiles a view is handed in a frame, so that all of them coming at once are not noticed. */
    private static final int NEW_TILES_PER_FRAME = 4;
    /** The renderer forgets a mesh it has not drawn for 120 frames (Entities::STATIC_CACHE_EVICT_FRAMES). */
    private static final int FORGOTTEN_AFTER = 100;
    private static final int PAUSE_FRAMES = 3;
    /** Of 255. More than a dark colour's rounding takes it back and forth. */
    private static final int HUE_STEP = 12;

    /**
     * Everything a tile's mesh depends on, besides which one it is. The picture is known by its contents: every player's
     * CloudRenderer has read its own.
     */
    private record Look(int picture, int width, int height, boolean fancy, float cellHeight, int hue, int tileCells) {

        int tilesX() {
            return Mth.positiveCeilDiv(this.width, this.tileCells);
        }

        int tilesZ() {
            return Mth.positiveCeilDiv(this.height, this.tileCells);
        }
    }

    /** One tile's mesh, the same for every view. It is freed once no view draws it and there is a newer one. */
    private static final class Mesh {

        private static final Map<String, Long> NAME_ADDRESSES = new HashMap<>();
        private static int made;

        private final Look look;
        private final PBRVertexWriter writer;
        private final String name = NAME_PREFIX + Integer.toHexString(made++);
        private final ByteBuffer nameBuffer = MemoryUtil.memUTF8(this.name, true);
        private final List<PendingLayer> layers;
        private int users;

        Mesh(Look look, PBRVertexWriter writer) {
            this.look = look;
            this.writer = writer;
            this.layers = List.of(new PendingLayer(NativeGeometry.GEOMETRY_TYPE_WORLD_CLOUD, 0, writer.vertexCount(), 0L,
                "clouds", writer.address(), this.name));
            NAME_ADDRESSES.put(this.name, MemoryUtil.memAddress(this.nameBuffer));
        }

        boolean isEmpty() {
            return this.writer.vertexCount() == 0;
        }

        void release() {
            this.users--;
            if (this.users == 0) {
                NAME_ADDRESSES.remove(this.name);
                MemoryUtil.memFree(this.nameBuffer);
                this.writer.close();
            }
        }
    }

    /** The newest mesh of each tile, shared by every view; it counts as one user of each. */
    private static Mesh[] newest = new Mesh[0];

    /** The mesh this view draws of each tile, and the frame it last did. */
    private Mesh[] drawn = new Mesh[0];
    private int[] drawnAt = new int[0];
    private int frame;
    private CloudRenderer.TextureData texture;
    private int picture;
    private int hue = 0xFFFFFFFF;
    /** Not right after the pipeline was built, see pause: a new view's just was. */
    private int pausedFrames = PAUSE_FRAMES;

    /**
     * The render pipeline was just rebuilt. A structure first built in the frames after that was traced before its
     * vertices had reached the GPU, and a few frames without clouds are not noticed.
     */
    void pause() {
        this.pausedFrames = PAUSE_FRAMES;
    }

    static long nameAddress(String name) {
        return Mesh.NAME_ADDRESSES.getOrDefault(name, 0L);
    }

    /** Adds the tiles within the clouds' range, where they are now. */
    void collect(CloudRenderer.TextureData texture, CloudStatus status, int color, float bottomY, int rangeChunks,
        Vec3 camera, long gameTime, float partialTicks, List<PendingEntity> out) {
        if (texture == null || status == CloudStatus.OFF) {
            return;
        }
        this.frame++;
        if (this.pausedFrames > 0) {
            this.pausedFrames--;
            return;
        }
        if (texture != this.texture) {
            this.texture = texture;
            this.picture = Arrays.hashCode(texture.cells());
        }

        int radiusCells = Mth.ceil(rangeChunks * 16 / CELL_SIZE);
        // Vanilla's 4 blocks, times Cloud Thickness.
        float thickness = 4.0f * com.g2806.radiante.client.option.Options.cloudThickness / 100.0f;
        int tileCells = radiusCells < SMALL_TILES_BELOW ? SMALL_TILE : LARGE_TILE;
        this.hue = hueOf(color, this.hue);
        Look look = new Look(this.picture, texture.width(), texture.height(), status == CloudStatus.FANCY, thickness,
            this.hue, tileCells);
        this.fit(look.tilesX() * look.tilesZ());

        float cloudOffset = (float) (gameTime % (texture.width() * 400L)) + partialTicks;
        double cloudX = (camera.x + cloudOffset * 0.030000001f) / CELL_SIZE;
        double cloudZ = (camera.z + 3.96f) / CELL_SIZE;
        // A tile is drawn when its middle is in range.
        int half = tileCells / 2;
        int budget = NEW_TILES_PER_FRAME;
        int firstX = Mth.floor((cloudX - radiusCells) / texture.width());
        int lastX = Mth.floor((cloudX + radiusCells) / texture.width());
        int firstZ = Mth.floor((cloudZ - radiusCells) / texture.height());
        int lastZ = Mth.floor((cloudZ + radiusCells) / texture.height());
        for (int pictureZ = firstZ; pictureZ <= lastZ; pictureZ++) {
            for (int pictureX = firstX; pictureX <= lastX; pictureX++) {
                for (int tileZ = 0; tileZ < look.tilesZ(); tileZ++) {
                    double z = (double) pictureZ * texture.height() + tileZ * tileCells - cloudZ;
                    for (int tileX = 0; tileX < look.tilesX(); tileX++) {
                        double x = (double) pictureX * texture.width() + tileX * tileCells - cloudX;
                        if (Mth.square(x + half) + Mth.square(z + half) > (double) radiusCells * radiusCells) {
                            continue;
                        }
                        int tile = tileZ * look.tilesX() + tileX;
                        if (this.needsHandingOver(tile, look)) {
                            if (budget > 0) {
                                budget--;
                                this.draw(tile, newest(tile, look, texture.cells()));
                            } else if (this.drawn[tile] == null || !this.isKnown(tile)) {
                                continue;
                            }
                        }
                        this.drawnAt[tile] = this.frame;
                        Mesh mesh = this.drawn[tile];
                        if (!mesh.isEmpty()) {
                            // Its own for each place in the sky, so that its motion is told from the frame before.
                            int id = 31 * (31 * (31 * EntityManager.CLOUD_ID + RadianteViews.current())
                                + pictureX * look.tilesX() + tileX) + pictureZ * look.tilesZ() + tileZ;
                            out.add(new PendingEntity(id, camera.x + x * CELL_SIZE, bottomY, camera.z + z * CELL_SIZE,
                                EntityManager.RAY_TRACING_CLOUD, mesh.layers, EntityManager.PREBUILT_BLAS_RIGID_SHARED));
                        }
                    }
                }
            }
        }
    }

    /** Whether the renderer still has the mesh it was given for this tile. */
    private boolean isKnown(int tile) {
        return this.frame - this.drawnAt[tile] <= FORGOTTEN_AFTER;
    }

    private boolean needsHandingOver(int tile, Look look) {
        return this.drawn[tile] == null || !this.isKnown(tile) || !this.drawn[tile].look.equals(look);
    }

    private void draw(int tile, Mesh mesh) {
        mesh.users++;
        if (this.drawn[tile] != null) {
            this.drawn[tile].release();
        }
        this.drawn[tile] = mesh;
    }

    /** Another picture or another size of tile: nothing there was is of any use. */
    private void fit(int tiles) {
        if (this.drawn.length != tiles) {
            this.close();
            this.drawn = new Mesh[tiles];
            this.drawnAt = new int[tiles];
        }
        if (newest.length != tiles) {
            releaseAll(newest);
            newest = new Mesh[tiles];
        }
    }

    @Override
    public void close() {
        releaseAll(this.drawn);
    }

    private static void releaseAll(Mesh[] meshes) {
        for (Mesh mesh : meshes) {
            if (mesh != null) {
                mesh.release();
            }
        }
        Arrays.fill(meshes, null);
    }

    private static Mesh newest(int tile, Look look, long[] cells) {
        Mesh mesh = newest[tile];
        if (mesh == null || !mesh.look.equals(look)) {
            if (mesh != null) {
                mesh.release();
            }
            mesh = new Mesh(look, build(look, cells, tile % look.tilesX(), tile / look.tilesX()));
            mesh.users++;
            newest[tile] = mesh;
        }
        return mesh;
    }

    private static PBRVertexWriter build(Look look, long[] cells, int tileX, int tileZ) {
        PBRVertexWriter writer = new PBRVertexWriter(256);
        writer.textureId(0)
            .glintTextureId(0)
            .glintEnabled(false)
            .alphaMode(PBRVertexWriter.ALPHA_MODE_OPAQUE)
            .coordinate(NativeGeometry.COORDINATE_WORLD)
            .albedoEmission(0.0f)
            .overlayEnabled(false)
            .computeQuadNormals(false);
        CloudFaces.forEach(cells, look.width(), look.height(), tileX * look.tileCells(), tileZ * look.tileCells(),
            look.tileCells(), look.fancy(),
            (side, x, z, sizeX, sizeZ, color) ->
                quad(writer, side, x, z, sizeX, sizeZ, look.cellHeight(), multiply(look.hue(), color)));
        writer.finish();
        return writer;
    }

    /** A face over sizeX x sizeZ cells from (x, z), wound so its normal points out of the cloud. */
    private static void quad(PBRVertexWriter writer, CloudFaces.Side side, int x, int z, int sizeX, int sizeZ, float top,
        int color) {
        float x0 = x * CELL_SIZE;
        float x1 = x0 + sizeX * CELL_SIZE;
        float z0 = z * CELL_SIZE;
        float z1 = z0 + sizeZ * CELL_SIZE;
        float[][] corners = switch (side) {
            case UP -> new float[][] {{x0, top, z0}, {x0, top, z1}, {x1, top, z1}, {x1, top, z0}};
            case DOWN -> new float[][] {{x1, 0, z0}, {x1, 0, z1}, {x0, 0, z1}, {x0, 0, z0}};
            case NORTH -> new float[][] {{x0, 0, z0}, {x0, top, z0}, {x1, top, z0}, {x1, 0, z0}};
            case SOUTH -> new float[][] {{x1, 0, z1}, {x1, top, z1}, {x0, top, z1}, {x0, 0, z1}};
            case WEST -> new float[][] {{x0, 0, z1}, {x0, top, z1}, {x0, top, z0}, {x0, 0, z0}};
            case EAST -> new float[][] {{x1, 0, z0}, {x1, top, z0}, {x1, top, z1}, {x1, 0, z1}};
        };
        for (float[] corner : corners) {
            writer.addVertex(corner[0], corner[1], corner[2]).setColor(color).setNormal(side.x, side.y, side.z);
        }
    }

    /**
     * The colour's hue at full brightness, or {@code before} while they look the same. It is all the shaders take from it
     * (clouds.rchit, phoneCloud): vanilla darkens its clouds at dusk little by little, and every step would be another mesh.
     */
    static int hueOf(int color, int before) {
        int red = color >> 16 & 0xFF;
        int green = color >> 8 & 0xFF;
        int blue = color & 0xFF;
        int peak = Math.max(1, Math.max(red, Math.max(green, blue)));
        red = red * 255 / peak;
        green = green * 255 / peak;
        blue = blue * 255 / peak;
        boolean same = Math.abs(red - (before >> 16 & 0xFF)) < HUE_STEP && Math.abs(green - (before >> 8 & 0xFF)) < HUE_STEP
            && Math.abs(blue - (before & 0xFF)) < HUE_STEP;
        return same ? before : 0xFF000000 | red << 16 | green << 8 | blue;
    }

    private static int multiply(int a, int b) {
        int red = (((a >> 16) & 0xFF) * ((b >> 16) & 0xFF)) / 255;
        int green = (((a >> 8) & 0xFF) * ((b >> 8) & 0xFF)) / 255;
        int blue = ((a & 0xFF) * (b & 0xFF)) / 255;
        return 0xFF000000 | red << 16 | green << 8 | blue;
    }
}
