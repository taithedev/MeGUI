package megui;

import java.io.IOException;
import java.io.InputStream;
import java.io.UncheckedIOException;
import java.lang.foreign.Arena;
import java.lang.foreign.SymbolLookup;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.Locale;

/** Finds the native library for this computer. */
final class Loader {
    private Loader() {}

    static SymbolLookup load() {
        String custom = System.getProperty("megui.library", System.getenv("MEGUI_LIBRARY"));
        if (custom != null) return open(Path.of(custom).toAbsolutePath());

        String name = System.getProperty("os.name").toLowerCase(Locale.ROOT), arch = System.getProperty("os.arch");
        boolean windows = name.startsWith("windows"), mac = name.startsWith("mac");
        String target = (windows ? "win" : mac ? "osx" : "linux") + "-" + (arch.equals("amd64") || arch.equals("x86_64") ? "x64" : arch.equals("aarch64") ? "arm64" : arch);
        String file = windows ? "megui_native.dll" : mac ? "libmegui_native.dylib" : "libmegui_native.so";
        try (InputStream in = Loader.class.getResourceAsStream("native/" + target + "/" + file)) {
            if (in == null) throw new UnsatisfiedLinkError("MeGUI has no native library for " + target + ". Run tools/build-native.sh, then build the jar again.");
            byte[] data = in.readAllBytes();
            // Windows cannot delete a library in use, so it is kept there and used again.
            if (windows) return open(keep(data, file));
            Path folder = Files.createTempDirectory("megui"), path = folder.resolve(file); // only this user can write there
            try {
                Files.write(path, data);
                return open(path);
            } finally {
                Files.deleteIfExists(path);
                Files.delete(folder);
            }
        } catch (IOException e) {
            throw new UncheckedIOException("MeGUI could not unpack its native library", e);
        }
    }

    private static Path keep(byte[] data, String file) throws IOException {
        Path folder = Files.createDirectories(Path.of(System.getProperty("java.io.tmpdir"), "megui-" + Integer.toHexString(Arrays.hashCode(data)))), path = folder.resolve(file);
        if (!Files.exists(path) || !Arrays.equals(Files.readAllBytes(path), data)) {
            Path fresh = Files.createTempFile(folder, "new", ".dll");
            Files.write(fresh, data);
            try {
                Files.move(fresh, path, java.nio.file.StandardCopyOption.REPLACE_EXISTING);
            } catch (IOException inUse) {
                return fresh; // another program has a different file loaded from there
            }
        }
        return path;
    }

    private static SymbolLookup open(Path path) {
        return SymbolLookup.libraryLookup(path, Arena.global());
    }
}
