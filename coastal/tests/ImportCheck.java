package com.alexbatalov.fallout2ce;
import java.io.*;
import java.nio.file.*;
public class ImportCheck {
 public static void main(String[] args) throws Exception {
 Path dir=Files.createTempDirectory("maine-import-test");
 Path patch=Paths.get(args[0],"patch001.dat");
 try {
 Files.write(dir.resolve("ddraw.ini"),new byte[]{1});
 try { MaineData.validate(dir.toFile()); throw new AssertionError("missing patch accepted"); } catch(IOException expected) {}
 Files.copy(patch,dir.resolve("patch001.dat"));
 MaineData.validate(dir.toFile());
 Files.copy(patch,dir.resolve("master.dat"));
 Files.copy(patch,dir.resolve("critter.dat"));
 Files.copy(patch,dir.resolve("patch000.dat"));
 MaineData.validate(dir.toFile());
 Files.copy(patch,dir.resolve("maine-indexes.dat")); MaineData.validate(dir.toFile());
 Files.write(dir.resolve("maine-indexes.dat"),new byte[]{1});
 try { MaineData.validate(dir.toFile()); throw new AssertionError("invalid optional archive accepted"); } catch(IOException expected) {}
 Files.delete(dir.resolve("patch001.dat"));
 try { MaineData.validate(dir.toFile()); throw new AssertionError("missing required archive accepted"); } catch(IOException expected) {}
 System.out.println("6 importer validation tests passed (Maine files only)");
 } finally { for(File f:dir.toFile().listFiles()) f.delete(); dir.toFile().delete(); }
 }
}