package com.alexbatalov.fallout2ce;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.util.Locale;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;
import java.util.zip.ZipOutputStream;

final class SaveArchive {
    private static final long MAX_BYTES = 256L * 1024 * 1024;
    private static final int MAX_FILES = 4096;

    private SaveArchive() {}

    private static File child(File dir, String name) throws IOException {
        File found = null;
        File[] files = dir.listFiles();
        if (files != null) {
            for (File file : files) {
                if (file.getName().equalsIgnoreCase(name)) {
                    if (found != null) throw new IOException("Conflicting save paths: " + name);
                    found = file;
                }
            }
        }
        return found == null ? new File(dir, name) : found;
    }

    private static boolean slotName(String name) {
        return name.matches("slot(?:0[1-9]|10)");
    }

    private static File saveRoot(File game) throws IOException {
        return child(child(game, "data"), "savegame");
    }

    private static boolean validHeader(File file) throws IOException {
        byte[] prefix = "FALLOUT SAVE FILE".getBytes(StandardCharsets.US_ASCII);
        if (!file.isFile()) return false;
        try (InputStream input = new FileInputStream(file)) {
            for (byte value : prefix) {
                if (input.read() != (value & 255)) return false;
            }
        }
        return true;
    }

    static void exportSaves(File game, OutputStream output) throws IOException {
        File[] slots = saveRoot(game).listFiles();
        if (slots == null) throw new IOException("No saves to export.");
        int count = 0;
        long total = 0;
        try (ZipOutputStream zip = new ZipOutputStream(output)) {
            for (File slot : slots) {
                String name = slot.getName().toLowerCase(Locale.ROOT);
                if (!slot.isDirectory() || !slotName(name) || !validHeader(child(slot, "save.dat"))) continue;
                long[] written = exportDirectory(slot, name, zip, total, count);
                total = written[0];
                count = (int) written[1];
            }
            if (count == 0) throw new IOException("No saves to export.");
        }
    }

    private static long[] exportDirectory(File dir, String prefix, ZipOutputStream zip,
                                          long total, int count) throws IOException {
        File[] files = dir.listFiles();
        if (files == null) throw new IOException("Cannot read " + dir.getName());
        for (File file : files) {
            String leaf = file.getName().toLowerCase(Locale.ROOT);
            String path = prefix + "/" + leaf;
            if (file.isDirectory()) {
                if (!path.matches("slot[0-9]{2}/proto(?:/(?:critters|items))?")) continue;
                long[] written = exportDirectory(file, path, zip, total, count);
                total = written[0];
                count = (int) written[1];
            } else if (file.isFile() && leafName(leaf)) {
                if (++count > MAX_FILES) throw new IOException("Too many save files.");
                zip.putNextEntry(new ZipEntry(path));
                try (InputStream input = new FileInputStream(file)) {
                    total = copy(input, zip, total);
                }
                zip.closeEntry();
            }
        }
        return new long[]{total, count};
    }

    private static boolean leafName(String name) {
        return name.matches("[a-z0-9_][a-z0-9_.-]{0,63}");
    }

    static void restoreSaves(File game, InputStream input) throws IOException {
        File target = saveRoot(game);
        File parent = target.getParentFile();
        if (!parent.isDirectory() && !parent.mkdirs()) throw new IOException("Cannot create save folder.");
        requireEmpty(target);
        File stage = File.createTempFile("maine-saves-", ".tmp", parent);
        if (!stage.delete() || !stage.mkdir()) throw new IOException("Cannot create restore staging folder.");
        try {
            long total = 0;
            int count = 0;
            try (ZipInputStream zip = new ZipInputStream(input)) {
                ZipEntry entry;
                while ((entry = zip.getNextEntry()) != null) {
                    if (entry.isDirectory() || ++count > MAX_FILES) throw new IOException("Invalid save archive entry.");
                    String path = entry.getName().toLowerCase(Locale.ROOT);
                    String[] parts = path.split("/", -1);
                    boolean flat = parts.length == 2;
                    boolean proto = parts.length == 4 && parts[1].equals("proto")
                        && (parts[2].equals("critters") || parts[2].equals("items"));
                    if ((!flat && !proto) || !slotName(parts[0]) || !leafName(parts[parts.length - 1])) {
                        throw new IOException("Invalid save archive path.");
                    }
                    File file = new File(stage, path);
                    File folder = file.getParentFile();
                    if (!folder.isDirectory() && !folder.mkdirs()) throw new IOException("Cannot stage save slot.");
                    if (!file.createNewFile()) throw new IOException("Duplicate save archive entry.");
                    try (FileOutputStream output = new FileOutputStream(file)) {
                        total = copy(zip, output, total);
                        output.getFD().sync();
                    }
                    zip.closeEntry();
                }
            }
            if (count == 0) throw new IOException("Save archive is empty.");
            File[] slots = stage.listFiles();
            if (slots == null) throw new IOException("Cannot read staged saves.");
            for (File slot : slots) {
                if (!validHeader(new File(slot, "save.dat"))) throw new IOException("Missing or invalid SAVE.DAT.");
            }
            requireEmpty(target);
            if (!stage.renameTo(target)) throw new IOException("Cannot publish restored saves.");
        } finally {
            removeStage(stage);
        }
    }

    private static void requireEmpty(File target) throws IOException {
        if (!target.exists()) return;
        String[] contents = target.list();
        if (contents == null || contents.length != 0) throw new IOException("Restore requires an empty save folder.");
    }

    private static long copy(InputStream input, OutputStream output, long total) throws IOException {
        byte[] buffer = new byte[65536];
        int n;
        while ((n = input.read(buffer)) != -1) {
            total += n;
            if (total > MAX_BYTES) throw new IOException("Save archive exceeds the size limit.");
            output.write(buffer, 0, n);
        }
        return total;
    }

    private static void removeStage(File dir) {
        File[] children = dir.listFiles();
        if (children != null) {
            for (File file : children) {
                if (file.isDirectory()) removeStage(file);
                else file.delete();
            }
            dir.delete();
        }
    }
}
