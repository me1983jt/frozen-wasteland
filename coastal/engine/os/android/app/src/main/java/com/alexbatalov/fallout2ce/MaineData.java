package com.alexbatalov.fallout2ce;

import java.io.File;
import java.io.IOException;
import java.io.RandomAccessFile;
import java.io.FileInputStream;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;

/** Pure Java validation shared with the host tests. No Android APIs. */
final class MaineData {
    static final String ART_PACK = "maine-art.pack";
    static final String ENV_PACK = "maine-env.pack";
    static final String HD_PACK = "maine-hd.pack";
    static final long MAX_ART_PACK = 32L * 1024 * 1024;
    static final long MAX_ENV_PACK = 64L * 1024 * 1024;
    static final String DIRECTORY = "maine-game";
    static final String[] OPTIONAL_ARCHIVES = {"patch000.dat", "patch002.dat", "f2_res.dat", "maine-indexes.dat", "maine-york-prototypes.dat", "maine-civilian-test.dat"};
    static final String[] FILES = {"master.dat", "critter.dat", "patch001.dat", "ddraw.ini"};
    static final String CONSOLIDATED_PATCH_SHA256 = "acb7fd1085dcd439fc68e0853307822bd48428623b214fc8e8ebcc6f11abb132";
    static final String DRESSED_CONSOLIDATED_PATCH_SHA256 = "02c07b0f0ac105531813a2f32a7679e08919b46a83e426cbca06e505923fc609";
    static final String COASTAL_PATCH_SHA256 = "a536169b5b564eb0b874f14bdb3161ee26975fb7871b370daf04614ca3201eed";
    static final String COASTAL_V14_PATCH_SHA256 = "9002eb4d31f77adbd1a83bd681e2cbd3e7a1c883598e1a6ecea2529f09de8d8f";
    static final String COASTAL_DRESSED_PATCH_SHA256 = "5b478bef9ae59b3784274592f844c1e8b2b587a83768c544a57be2684608cd67";
    static final String COASTAL_PREVIOUS_PATCH_SHA256 = "dbcdd42f673bdcf0bf2890fd9fcb69636fa01cc8709d47c827b8251b47343006";
    static final String COASTAL_HOUSES_PATCH_SHA256 = "d079eae0d5d6d6149e54539db88834831d8b1dd8a9c4895d47ae3b49140fd75b";
    static final String PATCH_SHA256 = "d496b62ca994a119c2a7e0f2068e362eac91a1842bef3a430a33d780d88398d9";
    static final String YORK_DISTRICTS_PATCH_SHA256 = "bf2a9d8d5244dea52bdd66d8b761c8e1648899300c112b5b25e55a4278f0c160";

    static File activeDirectory(File root) {
        File game = new File(root, DIRECTORY);
        return game.exists() ? game : root;
    }
    static long uintLE(RandomAccessFile f) throws IOException {
        return Integer.reverseBytes(f.readInt()) & 0xffffffffL;
    }
    static void validateArchive(File file) throws IOException {
        try (RandomAccessFile f = new RandomAccessFile(file, "r")) {
            long size = f.length();
            if (size < 12) throw new IOException(file.getName() + ": incomplete archive");
            f.seek(size - 8);
            long tree = uintLE(f), total = uintLE(f);
            if (total != size || tree < 4 || tree > size - 8) throw new IOException(file.getName() + ": invalid archive footer");
            long start = size - 8 - tree;
            f.seek(start);
            long count = uintLE(f);
            if (count == 0 || count > (tree - 4) / 17) throw new IOException(file.getName() + ": invalid archive directory");
            for (long i = 0; i < count; i++) {
                if (f.getFilePointer() + 4 > size - 8) throw new IOException(file.getName() + ": truncated entry");
                long nameLength = uintLE(f);
                if (nameLength == 0 || nameLength > 4096 || f.getFilePointer() + nameLength + 13 > size - 8)
                    throw new IOException(file.getName() + ": invalid entry name");
                f.seek(f.getFilePointer() + nameLength);
                int flag = f.readUnsignedByte();
                long raw = uintLE(f), packed = uintLE(f), offset = uintLE(f);
                if (flag > 1 || offset + packed > start || (flag == 0 && raw != packed))
                    throw new IOException(file.getName() + ": invalid entry bounds");
            }
            if (f.getFilePointer() != size - 8) throw new IOException(file.getName() + ": invalid directory length");
        }
    }
    // Structural validation; the native loader additionally compares every FRM to its original.
    static void validateArtPack(File file) throws IOException {
        try (RandomAccessFile f = new RandomAccessFile(file,"r")) {
            long end=f.length();
            if(end<10 || end>MAX_ART_PACK) throw new IOException("Invalid artwork pack size");
            byte[] magic=new byte[6]; f.readFully(magic);
            if(!java.util.Arrays.equals(magic,new byte[]{'M','A','R','T','1',0})) throw new IOException("Not a Maine artwork pack");
            int count=f.readInt();
            if(count<1 || count>256) throw new IOException("Invalid artwork count");
            String previous="";
            for(int i=0;i<count;i++) {
                byte[] name=new byte[12]; f.readFully(name);
                String key=new String(name,java.nio.charset.StandardCharsets.US_ASCII);
                int size=f.readInt();
                if(!key.matches("[a-z0-9_]{8}\\.frm") || key.compareTo(previous)<=0 || size<62 || size>8*1024*1024 || size>end-f.getFilePointer()) throw new IOException("Invalid artwork record");
                previous=key; f.seek(f.getFilePointer()+size);
            }
            if(f.getFilePointer()!=end) throw new IOException("Unexpected artwork data");
        }
    }
    static void publishArtPack(File staged, File dir) throws IOException {
        validateArtPack(staged);
        File dest=new File(dir,ART_PACK);
        // Rename inside the same filesystem; old file remains if rename fails.
        if(!staged.renameTo(dest)) throw new IOException("Could not install artwork pack");
    }
    static void validateHdPack(File file) throws IOException {
        try (RandomAccessFile f = new RandomAccessFile(file,"r")) {
            long end=f.length(); if(end<10 || end>MAX_ART_PACK) throw new IOException("Invalid HD artwork size");
            byte[] magic=new byte[6]; f.readFully(magic);
            if(!java.util.Arrays.equals(magic,new byte[]{'M','H','D','4','P',0})) throw new IOException("Not an HD artwork pack");
            int count=f.readInt(); if(count<1||count>24) throw new IOException("Invalid HD artwork count");
            String previous="";
            for(int i=0;i<count;i++) {
                byte[] name=new byte[12]; f.readFully(name); String key=new String(name,java.nio.charset.StandardCharsets.US_ASCII);
                int packed=f.readInt(), raw=f.readInt();
                if(!key.matches("(hmjmps|hfjmps)a[a-t]\\.frm") || key.compareTo(previous)<=0 || packed<1 || raw<34 || raw>MAX_ART_PACK || packed>end-f.getFilePointer()) throw new IOException("Invalid HD artwork record");
                previous=key; f.seek(f.getFilePointer()+packed);
            }
            if(f.getFilePointer()!=end) throw new IOException("Unexpected HD artwork data");
        }
    }
    static void validateEnvPack(File file) throws IOException {
        try(RandomAccessFile f=new RandomAccessFile(file,"r")) {
            long end=f.length(); if(end<10||end>MAX_ENV_PACK)throw new IOException("Invalid environment pack size");
            byte[] magic=new byte[6];f.readFully(magic);
            if(!java.util.Arrays.equals(magic,new byte[]{'M','E','N','V','1',0}))throw new IOException("Invalid environment pack magic");
            int count=f.readInt();if(count<1||count>8192)throw new IOException("Invalid environment count");
            String prev="";
            for(int i=0;i<count;i++) {
                int n=f.readUnsignedByte();if(n<1||n>96)throw new IOException("Invalid key length");
                byte[] name=new byte[n];f.readFully(name);String key=new String(name,java.nio.charset.StandardCharsets.US_ASCII);
                int size=f.readInt();if(!key.matches("maine-hd-env/[0-9]+/[a-z0-9_.-]+[.][0-5][.][0-9]+[.]rgba")||key.contains("..")||key.compareTo(prev)<=0||size<16||size%16!=0||size>1048576||size>end-f.getFilePointer())throw new IOException("Invalid environment record");
                prev=key;f.seek(f.getFilePointer()+size);
            }if(f.getFilePointer()!=end)throw new IOException("Trailing environment data");
        }
    }
    static boolean publishArtwork(File staged, File dir) throws IOException {
        boolean hd, env;
        try(RandomAccessFile f=new RandomAccessFile(staged,"r")) {byte[] m=new byte[6];f.readFully(m);hd=java.util.Arrays.equals(m,new byte[]{'M','H','D','4','P',0});env=java.util.Arrays.equals(m,new byte[]{'M','E','N','V','1',0});}
        if(env){validateEnvPack(staged);if(!staged.renameTo(new File(dir,ENV_PACK)))throw new IOException("Could not install environment pack");return true;}
        if(!hd){publishArtPack(staged,dir);return false;}
        validateHdPack(staged);
        if(!staged.renameTo(new File(dir,HD_PACK)))throw new IOException("Could not install HD artwork pack");
        return true;
    }
    static String sha256(File file) throws IOException {
        try (FileInputStream in = new FileInputStream(file)) {
            MessageDigest digest = MessageDigest.getInstance("SHA-256");
            byte[] buffer = new byte[65536]; int n;
            while ((n = in.read(buffer)) != -1) digest.update(buffer, 0, n);
            StringBuilder hex = new StringBuilder();
            for (byte b : digest.digest()) hex.append(String.format(java.util.Locale.ROOT, "%02x", b & 255));
            return hex.toString();
        } catch (NoSuchAlgorithmException e) { throw new IOException(e); }
    }
    static void validate(File dir) throws IOException {
        for (String name : FILES) {
            File f = new File(dir, name);
            if (!f.isFile() || f.length() == 0) throw new IOException("Missing or empty: " + name);
            if (name.endsWith(".dat")) validateArchive(f);
        }
        for (String name : OPTIONAL_ARCHIVES) {
            File optional = new File(dir, name);
            if (optional.exists()) validateArchive(optional);
        }
        File environment = new File(dir, ENV_PACK);
        if (environment.exists()) validateEnvPack(environment);
        String patchHash = sha256(new File(dir, "patch001.dat"));
        if (!COASTAL_PATCH_SHA256.equals(patchHash)
                && !COASTAL_V14_PATCH_SHA256.equals(patchHash)
                && !COASTAL_PREVIOUS_PATCH_SHA256.equals(patchHash)
                && !COASTAL_HOUSES_PATCH_SHA256.equals(patchHash)
                && !COASTAL_DRESSED_PATCH_SHA256.equals(patchHash)) {
            throw new IOException("patch001.dat must be from the Coastal tester or its approved closed-house update.");
        }
        boolean dressed = COASTAL_DRESSED_PATCH_SHA256.equals(patchHash);
        boolean hasStockPatch = new File(dir, "patch000.dat").isFile();
        File additionalPatch = new File(dir, "patch002.dat");
        String additionalHash = additionalPatch.isFile() ? sha256(additionalPatch) : "";
        if (dressed && (CONSOLIDATED_PATCH_SHA256.equals(additionalHash)
                || "f525b80cead824c646690e3e3c4da094a832cb13bd4913ad892b5c0776621308".equals(additionalHash))) {
            throw new IOException("The Entrance Fit patch002.dat overrides the dressed-town scenery list. Use the matching dressed-town patch002.dat or your original patch000.dat.");
        }
        boolean dressedConsolidated = DRESSED_CONSOLIDATED_PATCH_SHA256.equals(additionalHash);
        if (dressedConsolidated && !dressed) {
            throw new IOException("This patch002.dat requires the dressed-town patch001.dat.");
        }
        boolean entranceFitConsolidated = COASTAL_PATCH_SHA256.equals(patchHash)
                && CONSOLIDATED_PATCH_SHA256.equals(additionalHash);
        if (!hasStockPatch && !dressedConsolidated && !entranceFitConsolidated) {
            throw new IOException("Include patch000.dat or the verified consolidated patch002.dat for your patch001.dat.");
        }
    }
    /** Publish an already validated new import as one directory; never overwrite existing saves. */
    static void publish(File stage, File root) throws IOException {
        File dest = new File(root, DIRECTORY);
        if (dest.exists()) throw new IOException("A Maine data folder already exists. Back it up before replacing it.");
        if (!stage.renameTo(dest)) throw new IOException("Could not finalize the import.");
    }
}
