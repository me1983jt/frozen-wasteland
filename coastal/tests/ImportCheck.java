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
   try { MaineData.validate(dir.toFile()); throw new AssertionError("missing Maine index pack accepted"); } catch(IOException expected) {
    if (!expected.getMessage().contains("maine-indexes.dat")) throw expected;
   }
   // A structurally valid fixture stands in for the generated Maine index pack.
   Files.copy(patch,dir.resolve("maine-indexes.dat"));
   MaineData.validate(dir.toFile());
   // Original Fallout archives are not required or mounted by Maine startup.
   Files.copy(patch,dir.resolve("patch002.dat"));
   MaineData.validate(dir.toFile());
   Files.write(dir.resolve("patch002.dat"),new byte[]{1});
   try { MaineData.validate(dir.toFile()); throw new AssertionError("invalid optional archive accepted"); } catch(IOException expected) {}
   Files.delete(dir.resolve("patch002.dat"));
   Files.delete(dir.resolve("maine-indexes.dat"));
   try { MaineData.validate(dir.toFile()); throw new AssertionError("missing required index pack accepted"); } catch(IOException expected) {}
   Files.delete(dir.resolve("patch001.dat"));
   try { MaineData.validate(dir.toFile()); throw new AssertionError("missing required patch accepted"); } catch(IOException expected) {}
   System.out.println("Maine importer validation passed: patch and startup indexes required; original Fallout archives not required");
  } finally { for(File f:dir.toFile().listFiles()) f.delete(); dir.toFile().delete(); }
 }
}
