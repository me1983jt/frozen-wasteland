package com.alexbatalov.fallout2ce;
import java.io.*;
import java.nio.file.*;
public class ImportCheck {
 public static void main(String[] args) throws Exception {
 Path dir=Files.createTempDirectory("maine-import-test");
 Path patch=Paths.get(args[0],"patch001.dat");
 try {
 for(String name:MaineData.FILES) { if(name.equals("ddraw.ini")) Files.write(dir.resolve(name),new byte[]{1}); else Files.copy(patch,dir.resolve(name)); }
 try { MaineData.validate(dir.toFile()); throw new AssertionError("missing legacy or consolidated patch accepted"); } catch(IOException expected) {}
 Files.copy(patch,dir.resolve("patch002.dat"));
 try { MaineData.validate(dir.toFile()); throw new AssertionError("unapproved replacement patch accepted"); } catch(IOException expected) {}
 Files.copy(patch,dir.resolve("patch000.dat"));
 MaineData.validate(dir.toFile());
 Files.copy(patch,dir.resolve("f2_res.dat")); MaineData.validate(dir.toFile());
 Files.write(dir.resolve("f2_res.dat"),new byte[]{1});
 try { MaineData.validate(dir.toFile()); throw new AssertionError("invalid optional archive accepted"); } catch(IOException expected) {}
 Files.delete(dir.resolve("f2_res.dat")); Files.delete(dir.resolve("master.dat"));
 try { MaineData.validate(dir.toFile()); throw new AssertionError("missing required archive accepted"); } catch(IOException expected) {}
 System.out.println("6 importer validation tests passed (synthetic original archives)");
 } finally { for(File f:dir.toFile().listFiles()) f.delete(); dir.toFile().delete(); }
 }
}
