package dev.vibrantvisuals;

import com.hypixel.hytale.server.core.plugin.JavaPlugin;
import com.hypixel.hytale.server.core.plugin.JavaPluginInit;

import javax.annotation.Nonnull;
import java.util.logging.Level;

/**
 * Companion server-side plugin skeleton aligned with https://docs.hytale.com/.
 *
 * Scope:
 * - Official server plugins run in Java 25 and manage server-authoritative logic,
 *   weather/environment orchestration, and server performance diagnostics.
 * - Client-side rendering (GLSL/OpenGL) lives separately in shader-loader/.
 *
 * Build note: requires JDK 25+ and Gradle with HYTALE_HOME pointing at the
 * local Hytale installation containing Server/HytaleServer.jar.
 */
public class VibrantVisualsPlugin extends JavaPlugin {

    private long startTimeNanos;

    public VibrantVisualsPlugin(@Nonnull JavaPluginInit init) {
        super(init);
    }

    @Override
    protected void setup() {
        this.startTimeNanos = System.nanoTime();
        getLogger().at(Level.INFO).log(
            "VibrantVisualsServer setting up (pair with VibrantVisuals-Atmosphere asset pack)."
        );
    }

    @Override
    protected void start() {
        long elapsedMs = (System.nanoTime() - startTimeNanos) / 1_000_000L;
        getLogger().at(Level.INFO).log(
            "VibrantVisualsServer started in %d ms.", elapsedMs
        );
    }

    @Override
    protected void shutdown() {
        getLogger().at(Level.INFO).log("VibrantVisualsServer shutting down.");
    }
}
