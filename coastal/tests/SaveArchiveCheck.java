package com.alexbatalov.fallout2ce;

import java.io.ByteArrayInputStream;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.zip.ZipEntry;
import java.util.zip.ZipOutputStream;

public final class SaveArchiveCheck {
    public static void main(String[] args) throws Exception {
        Path root = Files.createTempDirectory("maine-save-check");
        try {
            Path original = root.resolve("original");
            Path slot = original.resolve("data/SAVEGAME/SLOT01");
            Files.createDirectories(slot.resolve("proto/critters"));
            byte[] save = "FALLOUT SAVE FILE test save".getBytes(StandardCharsets.US_ASCII);
            Files.write(slot.resolve("SAVE.DAT"), save);
            Files.write(slot.resolve("proto/critters/000001.pro"), new byte[]{42});
            ByteArrayOutputStream output = new ByteArrayOutputStream();
            SaveArchive.exportSaves(original.toFile(), output);
            Path restored = root.resolve("restored");
            Files.createDirectories(restored.resolve("data/savegame"));
            SaveArchive.restoreSaves(restored.toFile(), new ByteArrayInputStream(output.toByteArray()));
            Path restoredSlot = restored.resolve("data/savegame/slot01");
            if (!Arrays.equals(save, Files.readAllBytes(restoredSlot.resolve("save.dat")))
                || Files.readAllBytes(restoredSlot.resolve("proto/critters/000001.pro"))[0] != 42) {
                throw new AssertionError("Save or companion prototype was changed");
            }
            try {
                SaveArchive.restoreSaves(restored.toFile(), new ByteArrayInputStream(output.toByteArray()));
                throw new AssertionError("Existing save folder would be overwritten");
            } catch (IOException expected) {}

            ByteArrayOutputStream malformed = new ByteArrayOutputStream();
            try (ZipOutputStream zip = new ZipOutputStream(malformed)) {
                zip.putNextEntry(new ZipEntry("slot01/../../escape.dat"));
                zip.write(42);
                zip.closeEntry();
            }
            Path rejected = root.resolve("rejected");
            try {
                SaveArchive.restoreSaves(rejected.toFile(), new ByteArrayInputStream(malformed.toByteArray()));
                throw new AssertionError("Archive accepted an invalid path");
            } catch (IOException expected) {}
            if (Files.exists(rejected.resolve("data/savegame"))) throw new AssertionError("Rejected archive was published");
            System.out.println("Save archive round trip, companion data, conflict and invalid path checks passed");
        } finally {
            try (java.util.stream.Stream<Path> paths = Files.walk(root)) {
                for (Path path : (Iterable<Path>) paths.sorted(java.util.Comparator.reverseOrder())::iterator) {
                    Files.deleteIfExists(path);
                }
            }
        }
    }
}
