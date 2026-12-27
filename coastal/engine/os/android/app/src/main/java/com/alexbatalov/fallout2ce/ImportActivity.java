package com.alexbatalov.fallout2ce;

import android.app.Activity;
import android.app.AlertDialog;
import android.app.ProgressDialog;
import android.content.Intent;
import android.net.Uri;
import android.os.Bundle;
import androidx.documentfile.provider.DocumentFile;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.util.HashMap;
import java.util.Locale;
import java.util.Map;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/** Validate before starting SDL; import into an isolated folder without touching existing saves. */
public class ImportActivity extends Activity {
    private static final int IMPORT_REQUEST_CODE = 1;
    private static final int ART_REQUEST_CODE = 2;
    private static final int ATLAS_REQUEST_CODE = 3;
    private static final int EXPORT_SAVES = 4;
    private static final int RESTORE_SAVES = 5;
    private static final String ART_STAMP = "2026-12-26-png32";
    private boolean pickerOpen;
    private boolean repairingIndexes;

    @Override protected void onCreate(Bundle state) {
        super.onCreate(state);
        pickerOpen = state != null && state.getBoolean("pickerOpen");
        File root = getExternalFilesDir(null);
        if (root == null) { showError("Game storage is unavailable.", false); return; }
        try {
            MaineData.validate(MaineData.activeDirectory(root));
            if (!pickerOpen) showPlayMenu();
        } catch (IOException e) {
            File active = MaineData.activeDirectory(root);
            boolean existingInstall = new File(root, MaineData.DIRECTORY).exists()
                || new File(active, "patch001.dat").isFile();
            if (existingInstall) {
                if ("Missing or empty: maine-indexes.dat".equals(e.getMessage()) && !pickerOpen) {
                    new AlertDialog.Builder(this).setTitle("Maine startup data incomplete")
                        .setMessage("This install is missing maine-indexes.dat, a Maine startup file. Select the folder containing that file to add it. Existing game files and saves will be kept.")
                        .setPositiveButton("Add index file", (d, w) -> { repairingIndexes = true; chooseFolder(); })
                        .setNegativeButton("Exit", (d, w) -> finish()).setCancelable(false).show();
                } else {
                    showError("Existing Maine data could not be validated: " + e.getMessage() + " Back up the data before replacing it.", false);
                }
            } else if (!pickerOpen) {
                new AlertDialog.Builder(this).setTitle("Import Maine game data")
                    .setMessage("Select the folder with patch001.dat, maine-indexes.dat, and ddraw.ini. Maine does not use the original Fallout archives. This creates a separate game folder.")
                    .setPositiveButton("Choose folder", (d, w) -> chooseFolder())
                    .setNegativeButton("Exit", (d, w) -> finish()).setCancelable(false).show();
            }
        }
    }
    @Override protected void onSaveInstanceState(Bundle state) {
        state.putBoolean("pickerOpen", pickerOpen);
        super.onSaveInstanceState(state);
    }
    private void showPlayMenu() {
        new AlertDialog.Builder(this).setTitle("Maine Frozen Wasteland")
            .setItems(new String[]{"Play Maine world", "Import artwork", "Restore default artwork", "Preview Maine Gazetteer", "Export saves", "Restore saves"},(d,w)->{
                if(w==0) playMaine();
                else if(w==1) {
                    pickerOpen=true;
                    Intent picker=new Intent(Intent.ACTION_OPEN_DOCUMENT).setType("*/*").addCategory(Intent.CATEGORY_OPENABLE);
                    startActivityForResult(picker, ART_REQUEST_CODE);
                } else if(w==3) {
                    startActivityForResult(new Intent(this, AtlasActivity.class), ATLAS_REQUEST_CODE);
                } else if (w == 4 || w == 5) {
                    boolean export = w == 4;
                    Intent picker = new Intent(export ? Intent.ACTION_CREATE_DOCUMENT : Intent.ACTION_OPEN_DOCUMENT)
                        .addCategory(Intent.CATEGORY_OPENABLE).setType("application/zip");
                    if (export) picker.putExtra(Intent.EXTRA_TITLE, "Maine-Frozen-Wasteland-saves.zip");
                    pickerOpen = true;
                    startActivityForResult(picker, export ? EXPORT_SAVES : RESTORE_SAVES);
                } else new AlertDialog.Builder(this).setTitle("Restore default artwork?")
                    .setMessage("Remove the imported standard and HD artwork packs only. Keep a copy of the pack you downloaded. Game archives and saves stay unchanged.")
                    .setPositiveButton("Restore",(dd,ww)->{
                        File root=getExternalFilesDir(null);
                        if(root!=null) {
                            File pack=new File(MaineData.activeDirectory(root),MaineData.ART_PACK);
                            File env=new File(MaineData.activeDirectory(root),MaineData.ENV_PACK);
                            File hd=new File(MaineData.activeDirectory(root),MaineData.HD_PACK);
                            if((!pack.exists() || pack.delete()) && (!hd.exists() || hd.delete()) && (!env.exists() || env.delete())) {showPlayMenu();return;}
                        }
                        new AlertDialog.Builder(this).setMessage("Could not remove artwork pack.").setPositiveButton("Back",(a,b)->showPlayMenu()).show();
                    }).setNegativeButton("Cancel",(a,b)->showPlayMenu()).setCancelable(false).show();
            }).setNegativeButton("Exit",(d,w)->finish()).setCancelable(false).show();
    }
    private void importArtwork(Uri uri) {
        ProgressDialog progress=new ProgressDialog(this);
        progress.setMessage("Checking artwork pack…"); progress.setCancelable(false); progress.show();
        new Thread(()->{
            File temp=null; String failure=null;
            try {
                File root=getExternalFilesDir(null);
                if(root==null) throw new IOException("Game storage is unavailable.");
                File dir=MaineData.activeDirectory(root);
                MaineData.validate(dir);
                temp=File.createTempFile("maine-art-",".tmp",dir);
                try(InputStream in=getContentResolver().openInputStream(uri); FileOutputStream out=new FileOutputStream(temp)) {
                    if(in==null) throw new IOException("Cannot read artwork pack");
                    byte[] bytes=new byte[65536]; int n; long total=0;
                    while((n=in.read(bytes))!=-1) {
                        total+=n; if(total>MaineData.MAX_ENV_PACK) throw new IOException("Artwork pack is too large");
                        out.write(bytes,0,n);
                    }
                    out.getFD().sync();
                }
                MaineData.publishArtwork(temp,dir);
            } catch(IOException | RuntimeException e) {failure=e.getMessage()==null?e.toString():e.getMessage();}
            finally {if(temp!=null && temp.exists())temp.delete();}
            final String error=failure;
            runOnUiThread(()->{
                if(isFinishing()||isDestroyed())return;
                progress.dismiss();
                if(error==null) new AlertDialog.Builder(this).setTitle("Artwork imported").setMessage("Import standard, HD character, or HD environment packs separately. Missing or incompatible artwork retains classic rendering.").setPositiveButton("Play",(d,w)->startMainActivity()).setNegativeButton("Back",(d,w)->showPlayMenu()).setCancelable(false).show();
                else new AlertDialog.Builder(this).setTitle("Artwork not imported").setMessage(error).setPositiveButton("Back",(d,w)->showPlayMenu()).setCancelable(false).show();
            });
        }).start();
    }
    private void transferSaves(Uri uri, boolean export) {
        ProgressDialog progress = new ProgressDialog(this);
        progress.setMessage(export ? "Exporting saves…" : "Checking and restoring saves…");
        progress.setCancelable(false);
        progress.show();
        new Thread(() -> {
            String message;
            try {
                File root = getExternalFilesDir(null);
                if (root == null) throw new IOException("Game storage is unavailable.");
                File game = MaineData.activeDirectory(root);
                if (export) {
                    try (OutputStream output = getContentResolver().openOutputStream(uri, "wt")) {
                        if (output == null) throw new IOException("Cannot write backup.");
                        SaveArchive.exportSaves(game, output);
                    }
                } else {
                    try (InputStream input = getContentResolver().openInputStream(uri)) {
                        if (input == null) throw new IOException("Cannot read backup.");
                        SaveArchive.restoreSaves(game, input);
                    }
                }
                message = export ? "Saves exported." : "Saves restored.";
            } catch (IOException | RuntimeException e) {
                message = (export ? "Export failed: " : "Restore failed: ") + e.getMessage();
            }
            final String result = message;
            runOnUiThread(() -> {
                if (isFinishing() || isDestroyed()) return;
                progress.dismiss();
                new AlertDialog.Builder(this).setTitle("Maine saves").setMessage(result)
                    .setPositiveButton("Back", (d, w) -> showPlayMenu()).setCancelable(false).show();
            });
        }).start();
    }
    private void chooseFolder() {
        pickerOpen = true;
        startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE), IMPORT_REQUEST_CODE);
    }
    @Override protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request == EXPORT_SAVES || request == RESTORE_SAVES) {
            pickerOpen = false;
            Uri file = data == null ? null : data.getData();
            if (result == RESULT_OK && file != null) transferSaves(file, request == EXPORT_SAVES);
            else showPlayMenu();
            return;
        }
        if(request==ATLAS_REQUEST_CODE) { showPlayMenu(); return; }
        if(request==ART_REQUEST_CODE) {
            pickerOpen=false;
            Uri art=data==null?null:data.getData();
            if(result==RESULT_OK && art!=null) importArtwork(art); else showPlayMenu();
            return;
        }
        if (request != IMPORT_REQUEST_CODE) return;
        pickerOpen = false;
        Uri uri = data == null ? null : data.getData();
        if (result != RESULT_OK || uri == null) { finish(); return; }
        DocumentFile tree = DocumentFile.fromTreeUri(this, uri);
        if (tree == null) { showError("Cannot open this folder.", true); return; }
        importFiles(tree);
    }
    private void importFiles(DocumentFile tree) {
        ProgressDialog progress = new ProgressDialog(this);
        progress.setTitle("Importing Maine"); progress.setMessage("Copying and checking game files…");
        progress.setCancelable(false); progress.show();
        new Thread(() -> {
            File stage = null;
            String failure = null;
            try {
                File root = getExternalFilesDir(null);
                if (root == null) throw new IOException("Game storage is unavailable.");
                File existingGame = MaineData.activeDirectory(root);
                boolean repair = repairingIndexes && new File(existingGame, "patch001.dat").isFile();
                repairingIndexes = false;
                if (new File(root, MaineData.DIRECTORY).exists() && !repair) throw new IOException("Existing Maine data will not be overwritten.");
                Map<String, DocumentFile> inputs = new HashMap<>();
                for (DocumentFile file : tree.listFiles()) {
                    if (!file.isFile() || file.getName() == null) continue;
                    String name = file.getName().toLowerCase(Locale.ROOT);
                    if (MaineData.ENV_PACK.equals(name) && inputs.put(name, file) != null) {
                        throw new IOException("Duplicate input: " + name);
                    }
                    for (String optional : MaineData.OPTIONAL_ARCHIVES) if (optional.equals(name)) {
                        if (inputs.put(name, file) != null) throw new IOException("Duplicate input: " + name);
                    }
                    for (String required : MaineData.FILES) if (required.equals(name)) {
                        if (inputs.put(name, file) != null) throw new IOException("Duplicate input: " + name);
                    }
                }
                if (repair) {
                    DocumentFile indexFile = inputs.get("maine-indexes.dat");
                    if (indexFile == null) throw new IOException("Missing: maine-indexes.dat");
                    File stagedIndex = new File(existingGame, "maine-indexes.dat.repair");
                    File installedIndex = new File(existingGame, "maine-indexes.dat");
                    boolean installed = false;
                    try {
                        try (InputStream in = getContentResolver().openInputStream(indexFile.getUri());
                             FileOutputStream out = new FileOutputStream(stagedIndex)) {
                            if (in == null) throw new IOException("Cannot read maine-indexes.dat");
                            byte[] buffer = new byte[65536]; int n;
                            while ((n = in.read(buffer)) != -1) out.write(buffer, 0, n);
                            out.getFD().sync();
                        }
                        MaineData.validateArchive(stagedIndex);
                        if (installedIndex.exists() || !stagedIndex.renameTo(installedIndex)) throw new IOException("Could not install maine-indexes.dat");
                        installed = true;
                        MaineData.validate(existingGame);
                    } catch (IOException failure) {
                        stagedIndex.delete();
                        if (installed) installedIndex.delete();
                        throw failure;
                    }
                } else {
                    for (String required : MaineData.FILES) if (!inputs.containsKey(required)) throw new IOException("Missing: " + required);
                    stage = File.createTempFile("maine-import-", ".tmp", root);
                    if (!stage.delete() || !stage.mkdir()) throw new IOException("Cannot create import folder.");
                    java.util.List<String> copyNames = new java.util.ArrayList<>(java.util.Arrays.asList(MaineData.FILES));
                    for (String optional : MaineData.OPTIONAL_ARCHIVES) {
                        if (inputs.containsKey(optional)) copyNames.add(optional);
                    }
                    if (inputs.containsKey(MaineData.ENV_PACK)) copyNames.add(MaineData.ENV_PACK);
                    for (String name : copyNames) {
                        try (InputStream in = getContentResolver().openInputStream(inputs.get(name).getUri());
                             FileOutputStream out = new FileOutputStream(new File(stage, name))) {
                            if (in == null) throw new IOException("Cannot read " + name);
                            byte[] buffer = new byte[65536]; int n;
                            while ((n = in.read(buffer)) != -1) out.write(buffer, 0, n);
                            out.getFD().sync();
                        }
                    }
                    MaineData.validate(stage);
                    MaineData.publish(stage, root);
                }
            } catch (IOException | RuntimeException e) {
                failure = e.getMessage() == null ? e.toString() : e.getMessage();
            } finally {
                // Only remove our own staging files, never the active folder or unrelated files.
                if (stage != null && stage.exists()) {
                    for (String name : MaineData.FILES) new File(stage, name).delete();
                    for (String name : MaineData.OPTIONAL_ARCHIVES) new File(stage, name).delete();
                    new File(stage, MaineData.ENV_PACK).delete();
                    stage.delete();
                }
            }
            final String error = failure;
            runOnUiThread(() -> {
                if (isFinishing() || isDestroyed()) return;
                progress.dismiss();
                if (error == null) playMaine(); else showError(error, true);
            });
        }).start();
    }
    private void showError(String message, boolean retry) {
        AlertDialog.Builder b = new AlertDialog.Builder(this).setTitle("Maine data import").setMessage(message).setCancelable(false);
        if (retry) b.setPositiveButton("Choose another folder", (d,w) -> chooseFolder()).setNegativeButton("Exit", (d,w) -> finish());
        else b.setPositiveButton("Exit", (d,w) -> finish());
        b.show();
    }
    private void playMaine() {
        File root = getExternalFilesDir(null);
        if (root == null) { showError("Game storage is unavailable.", false); return; }
        File game = MaineData.activeDirectory(root);
        if (artCurrent(game)) { startMainActivity(); return; }
        ProgressDialog progress = new ProgressDialog(this);
        progress.setTitle("Maine art");
        progress.setMessage("Installing the town pictures. This happens once.");
        progress.setCancelable(false);
        progress.show();
        new Thread(() -> {
            String failure = null;
            try { installArt(game); }
            catch (IOException e) { failure = e.getMessage() == null ? e.toString() : e.getMessage(); }
            final String error = failure;
            runOnUiThread(() -> {
                if (isFinishing() || isDestroyed()) return;
                progress.dismiss();
                if (error != null) {
                    new AlertDialog.Builder(this).setTitle("Art not installed")
                        .setMessage(error + " The game can still open with plain pictures.")
                        .setPositiveButton("Play", (d, w) -> startMainActivity())
                        .setCancelable(false).show();
                } else startMainActivity();
            });
        }).start();
    }
    private static boolean artCurrent(File game) {
        File ready = new File(game, "art-32bit/.ready");
        if (!ready.isFile() || ready.length() != ART_STAMP.length()) return false;
        try (InputStream in = new java.io.FileInputStream(ready)) {
            byte[] stamp = new byte[ART_STAMP.length()];
            return in.read(stamp) == stamp.length && ART_STAMP.equals(new String(stamp, StandardCharsets.US_ASCII));
        } catch (IOException e) { return false; }
    }
    private static void deleteTree(File file) {
        File[] kids = file.listFiles();
        if (kids != null) for (File kid : kids) deleteTree(kid);
        file.delete();
    }
    private void installArt(File game) throws IOException {
        File dest = new File(game, "art-32bit");
        if (dest.exists()) deleteTree(dest);
        if (!dest.mkdirs()) throw new IOException("Cannot create the art folder.");
        byte[] buffer = new byte[65536];
        int count = 0;
        try (InputStream raw = getAssets().open("art-32bit.zip");
             ZipInputStream zip = new ZipInputStream(raw)) {
            ZipEntry entry;
            while ((entry = zip.getNextEntry()) != null) {
                String name = entry.getName().replace('\\', '/');
                if (name.startsWith("/") || name.contains("..") || name.isEmpty()) throw new IOException("Bad art entry.");
                File out = new File(dest, name);
                String destPath = dest.getCanonicalPath();
                String outPath = out.getCanonicalPath();
                if (!outPath.equals(destPath) && !outPath.startsWith(destPath + File.separator)) throw new IOException("Bad art entry.");
                if (entry.isDirectory()) {
                    if (!out.isDirectory() && !out.mkdirs()) throw new IOException("Cannot create the art folder.");
                    continue;
                }
                File parent = out.getParentFile();
                if (parent != null && !parent.isDirectory() && !parent.mkdirs()) throw new IOException("Cannot create the art folder.");
                try (FileOutputStream output = new FileOutputStream(out)) {
                    int n;
                    while ((n = zip.read(buffer)) != -1) output.write(buffer, 0, n);
                }
                if (name.endsWith(".png")) count++;
                zip.closeEntry();
            }
        }
        if (count < 1000) throw new IOException("The art pack is incomplete (" + count + " pictures).");
        try (FileOutputStream stamp = new FileOutputStream(new File(dest, ".ready"))) {
            stamp.write(ART_STAMP.getBytes(StandardCharsets.US_ASCII));
            stamp.getFD().sync();
        }
    }
    private void startMainActivity() {
        startActivity(new Intent(this, MainActivity.class));
        finish();
    }
}
