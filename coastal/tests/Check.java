package com.alexbatalov.fallout2ce;
import java.io.*;
public class Check {public static void main(String[] a)throws Exception{File dir=new File(a[0]);MaineData.validateArchive(new File(dir,"patch001.dat"));if(!MaineData.sha256(new File(dir,"patch001.dat")).equals(MaineData.COASTAL_V14_PATCH_SHA256))throw new AssertionError();System.out.println("Coastal DAT structural validation and checksum passed");}}
