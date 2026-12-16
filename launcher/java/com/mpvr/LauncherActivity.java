// MPVR_LAUNCHER_DEV1442: the setup window shown before the game (a 2D panel in the headset). The player's own Max Payne Mobile 1.7 APK and its OBB
// and optionally a PC language pack (Nexus "MP1 - <Language> Localization.7z") are found in Download (or chosen with the file picker), checked,
// copied where the game looks for them, and a language pack is converted for the game. Every step is shown: file, size, source, destination, speed.
// Nothing of the game or of a language comes with this app. Runs in its own process (":launcher"), so the game can be restarted from here.
package com.mpvr;

import android.app.Activity;
import android.app.ActivityManager;
import android.content.Intent;
import android.database.Cursor;
import android.graphics.Color;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.os.Handler;
import android.os.Looper;
import android.os.StatFs;
import android.provider.OpenableColumns;
import android.provider.Settings;
import android.util.Log;
import android.view.Gravity;
import android.view.View;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.LinearLayout;
import android.widget.ProgressBar;
import android.widget.RadioButton;
import android.widget.RadioGroup;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.File;
import java.io.FileOutputStream;
import java.io.InputStream;
import java.io.FileInputStream;
import java.io.OutputStream;
import java.security.MessageDigest;
import java.util.ArrayList;
import java.util.Enumeration;
import java.util.List;
import java.util.Locale;
import java.util.regex.Pattern;
import java.util.zip.ZipEntry;
import java.util.zip.ZipFile;

public class LauncherActivity extends Activity {
    static final String TAG = "MPVR_LAUNCHER_DEV1442";
    static final String LIB_SHA = "ae348a1c464dc36b20a9f697759fd7d67109f60f8bff0d7ec3213bff1de236d9";   // libMaxPayne.so of Max Payne Mobile 1.7, arm64-v8a (= game.cpp kSupportedLibSha256)
    static final String LIB_ENTRY = "lib/arm64-v8a/libMaxPayne.so";
    static final Pattern OBB_NAME = Pattern.compile("main\\.\\d+\\.com\\.rockstar\\.maxpayne\\.obb", Pattern.CASE_INSENSITIVE);
    // the game's languages: index = GAME LANGUAGE (game.cpp kGameLangCode / kGameLangRas / kGameLangMsf)
    static final String[] CODE = {"en-US", "fr-FR", "es-ES", "it-IT", "ru-RU", "ja-JP", "de-DE", "cs-CZ"};   // MPVR_CZ_INSTALLER_DEV1451: 7 = Czech (the game's language 9, English slot)
    static final String[] LANG = {"English", "French", "Spanish", "Italian", "Russian", "Japanese", "German", "Czech (Cestina)"};
    static final String[] RAS = {null, "x_french.ras", "x_spanish.ras", "x_italian.ras", "x_russian.ras", "x_japanese.ras", "x_german.ras", "localization/cs-CZ/x_english.ras"};
    static final String[] MSF = {null, "MaxPayneSoundsFrenchv2.msf", "MaxPayneSoundsSpanishv2.msf", "MaxPayneSoundsItalianv2.msf", "MaxPayneSoundsRussianv2.msf", "MaxPayneSoundsJapanesev3.msf", "MaxPayneSoundsGermanv2.msf", null};
    static final int PICK = 7;

    static boolean s_lib;
    static { try { System.loadLibrary("mpvr_pclang"); s_lib = true; } catch (Throwable t) { Log.e(TAG, "no converter library: " + t); } }
    static native boolean nativeConvert(String src, String baseRas, String mainMsf, String outRas, String outMsf, String tmpDir, LauncherActivity cb);

    // one file the launcher found or was given
    static class Item {
        int kind;          // 0 APK, 1 OBB, 2 language pack, 3 Czech VR pack, 4 Czech installers (MPVR_CZ_INSTALLER_DEV1451)
        File file; Uri uri; String name; long size;
        String verdict = ""; boolean ok; int lang = -1; String langWord = "";
        CheckBox box; Boolean want;   // want: the player's own tick, kept when the list is drawn again
    }

    final Handler ui = new Handler(Looper.getMainLooper());
    File files, root, obbDir, loc;
    LinearLayout list, langBox; TextView status, logView, head, prog; ProgressBar bar; ScrollView logScroll; Button play, go, stop, access; RadioGroup langPick;
    final List<Item> items = new ArrayList<>();
    boolean modsView; Button modsBtn;   /* MPVR_LAUNCHER_MODS_TAB_DEV1493 */
    volatile boolean busy, restartGame; Runnable countdown; int count;

    static final String[][] MODS = {   /* MPVR_LAUNCHER_MODS_DEV1492: name, page, what the game uses */
        {"MP1 Localization (Nexus)", "https://www.nexusmods.com/maxpayne/mods/24", "a language pack: choose it under 2. LANGUAGE"},
        {"25th Anniversary Remaster (Nexus)", "https://www.nexusmods.com/maxpayne/mods/45", "4K textures in data/Database: GRAPHICS > 4K TEXTURES (NEXUS)"},
        {"\u010ce\u0161tina Full", "https://www.abcgames.cz/?p=preklady_zobraz&id=2551", "Czech texts, comics, HUD and fonts: choose CESTINA under the language"},
        {"MP1-German-converted.rar", "https://steamcommunity.com/sharedfiles/filedetails/?id=945245625", "German texts, comics, HUD and voices: choose GERMAN under the language"} };   /* MPVR_RAR_PACK_1120: the German pack (.rar) */   /* MPVR_LAUNCHER_CZ_MOD_DEV1494 */
    static final int PICK_MOD = 20;
    static native int nativeUnpackMod(String src, String outDir, String prefix, LauncherActivity cb);
    String progWhat = "Converting the language pack";
    boolean modInstalled(int m) { if (m == 2) return langReady(7); if (m == 3) return langReady(6); if (m == 0) { for (int l = 1; l <= 6; l++) if (langReady(l)) return true; return false; } return new File(root, "mpvr_mod_mp25.done").exists(); }
    boolean modOn(int m) { int sel = readSelected(); if (m == 0) return sel >= 1 && sel <= 6; if (m == 2) return sel == 7; if (m == 3) return sel == 6; return !new File(root, "mpvr_mod_mp25.off").exists(); }   /* MPVR_LAUNCHER_MOD_ONOFF_DEV1496 */
    void setModOn(int m, boolean on) {
        if (m == 1) { File f = new File(root, "mpvr_mod_mp25.off"); if (on) f.delete(); else try { new FileOutputStream(f).close(); } catch (Exception e) { log("Cannot switch the Remaster off: " + e); return; }
            log("25th Anniversary Remaster: " + (on ? "ON (the game uses its 4K textures)" : "OFF (the game's own textures; the files stay installed)")); restartGame = true; return; }
        if (!on) { selectLanguage(0); return; }
        if (m == 2) { selectLanguage(7); return; }
        if (m == 3) { if (langReady(6)) selectLanguage(6); return; }   /* MPVR_RAR_PACK_1120 */
        for (int l = 1; l <= 6; l++) if (langReady(l)) { selectLanguage(l); return; } }
    void pickMod(int m) { if (busy) { log("Busy: wait until the current install ends."); return; } cancelCountdown();
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT); i.addCategory(Intent.CATEGORY_OPENABLE); i.setType("*/*");
        try { startActivityForResult(i, PICK_MOD + m); } catch (Exception e) { log("No file picker in this headset: " + e); } }
    void modChosen(int m, Uri u) {
        Item it = new Item(); it.uri = u; it.name = "?"; it.size = -1;
        try (Cursor c = getContentResolver().query(u, null, null, null, null)) { if (c != null && c.moveToFirst()) { it.name = c.getString(c.getColumnIndex(OpenableColumns.DISPLAY_NAME)); int si = c.getColumnIndex(OpenableColumns.SIZE); if (si >= 0) it.size = c.getLong(si); } } catch (Exception e) {}
        log("Mod " + MODS[m][0] + ": chosen " + it.name + " (" + (it.size >= 0 ? mb(it.size) : "size unknown") + ")");
        if (m == 0 || m == 2 || m == 3) { final boolean ok = classify(it) && (m == 0 || m == 3 ? it.kind == 2 : it.kind == 3 || it.kind == 4);   /* MPVR_LAUNCHER_CZ_MOD_DEV1494 */
            if (!ok) { log(m == 0 || m == 3 ? "  not a language pack (.7z / .rar / .mpm / .ras from MP1 Localization): nothing installed" : "  not the Cestina Full download (max-payne-cz-full.zip or MaxPayneCZ-*.exe): nothing installed"); return; }
            if (!it.ok) { log("  " + it.verdict); return; }
            items.add(it); List<Item> one = new ArrayList<>(); one.add(it); runWork(one); return; }
        if (!it.name.toLowerCase(Locale.US).endsWith(".7z")) { log("  not the Remaster .7z: nothing installed"); return; }
        installMp25(it);
    }
    void installMp25(Item it) {   // MPVR_LAUNCHER_MODS_DEV1492: data/database of the 25th Anniversary Remaster -> maxpayne/data/Database (the game reads loose files first)
        final long need = 4700L << 20, free = new StatFs(files.getPath()).getAvailableBytes();
        if (free < need) { log("  NOT ENOUGH SPACE: " + mb(need) + " needed, " + mb(free) + " free"); return; }
        if (!s_lib) { log("  the unpacker library is missing"); return; }
        busy = true; go.setEnabled(false); play.setEnabled(false); bar.setVisibility(View.VISIBLE); progWhat = "Installing the Remaster textures";
        new Thread(() -> { int n = -1; long t0 = System.currentTimeMillis();
            try (android.os.ParcelFileDescriptor fd = getContentResolver().openFileDescriptor(it.uri, "r")) {
                File out = new File(root, "data/Database"); out.mkdirs(); new File(root, "mpvr_mod_mp25.done").delete();
                log("  unpacking data/database (textures, levels, skins; no sounds, HUD or PC menus) to " + out.getPath() + " ...");
                n = nativeUnpackMod("/proc/self/fd/" + fd.getFd(), out.getPath(), "data/database/", this);
                if (n > 0) try (FileOutputStream o = new FileOutputStream(new File(root, "mpvr_mod_mp25.done"))) { o.write(("files " + n + " from " + it.name + "\n").getBytes()); }
            } catch (Exception e) { log("  FAILED: " + e); }
            final int fn = n; final long dt = System.currentTimeMillis() - t0; busy = false;
            ui.post(() -> { bar.setVisibility(View.GONE); prog.setText(""); progWhat = "Converting the language pack";
                if (fn > 0) { log(String.format(Locale.US, "  INSTALLED: %d files in %.0f s. In the game: GRAPHICS > 4K TEXTURES (NEXUS) = ON (from the next level load).", fn, dt / 1000.0)); restartGame = true; }
                else log("  NOT INSTALLED (see the lines above)");
                render(); }); }).start();
    }
    void openUrl(String u) { try { startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(u))); log("Opening " + u); } catch (Exception e) { log("No browser to open " + u + ": " + e); } }
    // ---------- a new version (MPVR_UPDATE_1113) ----------
    static final String UPDATE_URL = "";   // set by the release build; empty (DEV) = no check, no internet
    LinearLayout updBox; boolean updBusy;
    static boolean updHost(String u) { try { Uri q = Uri.parse(u); String h = q.getHost(); if (!"https".equals(q.getScheme()) || h == null || q.getUserInfo() != null) return false; h = h.toLowerCase(Locale.US);
        return h.equals("sidequestvr.com") || h.endsWith(".sidequestvr.com") || h.equals("github.com"); } catch (Exception e) { return false; } }
    static String updText(Object o, int max) { String t = o == null ? "" : o.toString().replaceAll("\\p{Cntrl}", " ").trim(); return t.length() > max ? t.substring(0, max) : t; }
    void checkUpdate() {   // one plain GET of a small text file: nothing about the player or the headset is sent; without internet the launcher works as before
        if (UPDATE_URL.isEmpty()) { updBar("", 0); return; } if (updBusy) return; updBusy = true; updBar("Checking for a new version...", 0);
        new Thread(() -> {
            java.net.HttpURLConnection c = null;
            try {
                c = (java.net.HttpURLConnection) new java.net.URL(UPDATE_URL).openConnection(); c.setConnectTimeout(6000); c.setReadTimeout(6000); c.setUseCaches(false); c.setRequestProperty("User-Agent", "MPN-Launcher");
                if (c.getResponseCode() != 200) { log("Update check: the server answered " + c.getResponseCode()); ui.post(() -> updBar("The update check did not work. Try again later.", 1)); return; }
                java.io.ByteArrayOutputStream o = new java.io.ByteArrayOutputStream(); byte[] b = new byte[4096]; int n; try (InputStream in = c.getInputStream()) { while ((n = in.read(b)) > 0) { o.write(b, 0, n); if (o.size() > 65536) throw new Exception("the file is too big"); } }
                org.json.JSONObject j = new org.json.JSONObject(new String(o.toByteArray(), "UTF-8")); final long have = getPackageManager().getPackageInfo(getPackageName(), 0).getLongVersionCode(), latest = j.getLong("versionCode");
                final String rp = j.optString("report", ""); if (repHost(rp)) { repUrl = rp; getSharedPreferences("report", 0).edit().putString("url", rp).apply(); }   /* MPVR_REPORT_1179 */
                if (latest <= have) { log("Update check: this is the newest version."); ui.post(() -> updBar("You have the newest version.", 2)); return; }
                final String name = updText(j.opt("versionName"), 24), url = j.optString("url", ""); final StringBuilder news = new StringBuilder(); org.json.JSONArray a = j.optJSONArray("news");
                for (int i = 0; a != null && i < a.length() && i < 4; i++) news.append(i > 0 ? "\n" : "").append("\u2022 ").append(updText(a.opt(i), 110));
                if (!updHost(url)) { log("Update check: version " + name + " is out, but its link is not valid."); ui.post(() -> updBar("The update check did not work. Try again later.", 1)); return; }
                log("Update check: version " + name + " is out (build " + latest + ", here " + have + ")."); 
                final String apk = j.optString("apk", ""), hash = j.optString("sha256", "").toLowerCase(Locale.US); final long size = j.optLong("size", 0);   /* MPVR_UPDATE_SELF_1173 */
                final boolean self = updHost(apk) && apk.endsWith(".apk") && hash.matches("[0-9a-f]{64}") && size > 0;
                String pu = "", ph = ""; long ps = 0; org.json.JSONArray pa = j.optJSONArray("patches");   /* MPVR_UPDATE_DELTA_1175: only the changes from the installed build */
                for (int i = 0; self && pa != null && i < pa.length(); i++) { org.json.JSONObject q = pa.optJSONObject(i); if (q == null || q.optLong("from", -1) != have) continue; String u1 = q.optString("url", ""), h1 = q.optString("sha256", "").toLowerCase(Locale.US); long s1 = q.optLong("size", 0); if (updHost(u1) && h1.matches("[0-9a-f]{64}") && s1 > 0 && s1 < size) { pu = u1; ph = h1; ps = s1; } }
                final String pu1 = pu, ph1 = ph; final long ps1 = ps;
                ui.post(() -> { updPat = pu1; updPatHash = ph1; updPatSize = ps1; updName = name; updPage = url; updNews = news.toString(); updApk = self ? apk : ""; updHash = hash; updSize = size; showUpdate(null); });
            } catch (Exception e) { log("Update check skipped (no internet?): " + e.getClass().getSimpleName()); ui.post(() -> updBar("Could not check for updates (no internet?).", 1)); }
            finally { if (c != null) c.disconnect(); updBusy = false; }
        }, "update").start();
    }
    String myVersion() { try { android.content.pm.PackageInfo p = getPackageManager().getPackageInfo(getPackageName(), 0); return p.versionName + "  (build " + p.getLongVersionCode() + ")"; } catch (Exception e) { return "?"; } }
    void updColor(int c) { GradientDrawable g = new GradientDrawable(); g.setColor(c); g.setCornerRadius(14); updBox.setBackground(g); }
    void updBar(String state, int kind) {   // MPVR_UPDATE_BAR_1172: always the first row of the window: this version and what the check says; kind 0 plain, 1 failed, 2 newest
        if (isFinishing() || updBox == null) return; updBox.removeAllViews(); updColor(kind == 2 ? Color.rgb(22, 66, 36) : Color.rgb(44, 46, 54));
        LinearLayout t = new LinearLayout(this); t.setOrientation(LinearLayout.VERTICAL); t.addView(text("VERSION " + myVersion(), 20, Color.WHITE, true)); if (!state.isEmpty()) t.addView(text(state, 15, Color.rgb(215, 220, 215), false));
        updBox.addView(t, new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f));
        if (!UPDATE_URL.isEmpty()) { Button u = button("Check for update", Color.rgb(60, 62, 70)); u.setOnClickListener(v -> checkUpdate()); updBox.addView(u, lp(18, 0)); }
    }
    String updName = "", updPage = "", updNews = "", updApk = "", updHash = "", updPat = "", updPatHash = ""; long updSize, updPatSize; boolean updWait; volatile boolean updRun; android.content.BroadcastReceiver updRecv; TextView updLine;
    void showUpdate(String problem) {
        if (isFinishing() || updBox == null) return; updBox.removeAllViews(); updColor(Color.rgb(120, 24, 20));
        LinearLayout t = new LinearLayout(this); t.setOrientation(LinearLayout.VERTICAL); t.addView(text("NEW VERSION " + updName + " IS OUT", 20, Color.WHITE, true)); if (problem != null) t.addView(text(problem, 15, Color.rgb(255, 225, 120), true)); else if (!updNews.isEmpty()) t.addView(text(updNews, 15, Color.rgb(245, 225, 215), false));
        t.addView(text("You have " + myVersion() + ". " + (updApk.isEmpty() ? "UPDATE opens the download page." : "UPDATE downloads " + mb(updPat.isEmpty() ? updSize : updPatSize) + " and installs it.") + " Your saves and settings stay.", 14, Color.rgb(235, 200, 190), false));
        updBox.addView(t, new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f));
        Button u = button("Update", Color.rgb(30, 120, 50)); u.setOnClickListener(v -> { if (updApk.isEmpty()) openUrl(updPage); else updStart(); }); updBox.addView(u, lp(18, 0));
        if (problem != null && !updApk.isEmpty()) { Button w = button("Open page", Color.rgb(60, 62, 70)); w.setOnClickListener(v -> openUrl(updPage)); updBox.addView(w, lp(0, 0)); }
        Button l = button("Later", Color.rgb(60, 62, 70)); l.setOnClickListener(v -> updBar("Version " + updName + " is out.", 0)); updBox.addView(l, lp(0, 0));
    }
    // ---------- the update downloads and installs itself (MPVR_UPDATE_SELF_1173) ----------
    void updStart() {
        if (updRun) return; if (busy) { log("Update: wait until the search or the installation is finished."); return; }
        if (!getPackageManager().canRequestPackageInstalls()) {   // Android asks for this once
            try { updWait = true; startActivity(new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES, Uri.parse("package:" + getPackageName()))); log("Update: allow MP:N to install apps, then come back."); showUpdate("Allow MP:N to install apps, then come back and select UPDATE."); return; }
            catch (Exception e) { updWait = false; log("Update: no settings page for installing apps (" + e.getClass().getSimpleName() + "), the installer will ask."); }
        }
        if (!Settings.canDrawOverlays(this) && !getSharedPreferences("report", 0).getBoolean("restartAsked", false)) {   // MPVR_RESTART_1180: asked once; without it the update works, only the window does not open again by itself
            getSharedPreferences("report", 0).edit().putBoolean("restartAsked", true).apply();
            try { updWait = true; startActivity(new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION, Uri.parse("package:" + getPackageName()))); log("Update: allow MP:N to appear on top, then come back."); showUpdate("Allow MP:N to appear on top, then come back: after the update it opens again by itself. If you do not want it, just come back and select UPDATE."); return; }
            catch (Exception e) { updWait = false; log("Update: no settings page for opening again (" + e.getClass().getSimpleName() + ")"); }
        }
        long free = new StatFs(getFilesDir().getPath()).getAvailableBytes(), need = updSize + (400L << 20); if (free < need) { log("Update: free space " + mb(free) + ", needed " + mb(need)); showUpdate("Not enough free space: " + mb(need) + " is needed, " + mb(free) + " is free."); return; }
        cancelCountdown(); busy = updRun = true; go.setEnabled(false); play.setEnabled(false); getWindow().addFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        updBox.removeAllViews(); updColor(Color.rgb(30, 60, 110)); LinearLayout t = new LinearLayout(this); t.setOrientation(LinearLayout.VERTICAL); t.addView(text("UPDATING TO " + updName, 20, Color.WHITE, true)); updLine = text("Connecting...", 15, Color.rgb(215, 225, 240), false); t.addView(updLine); updBox.addView(t, new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f));
        Button x = button("Cancel", Color.rgb(60, 62, 70)); x.setOnClickListener(v -> updRun = false); updBox.addView(x, lp(18, 0)); bar.setProgress(0); bar.setVisibility(View.VISIBLE);
        final String apk = updApk, hash = updHash, pat = updPat, patHash = updPatHash; final long size = updSize, patSize = updPatSize;
        new Thread(() -> { String f = pat.isEmpty() ? "" : updLoad(apk, hash, size, pat, patHash, patSize); if (f != null && updRun) { if (!pat.isEmpty()) log("Update: the small update did not work (" + f + "), downloading the whole APK"); f = updLoad(apk, hash, size, null, null, 0); }
            if (f != null) { final String e = f.isEmpty() ? "The update was cancelled." : f; ui.post(() -> updEnd(e)); } }, "update-load").start();
    }
    void updSay(String m, long have, long size) { ui.post(() -> { if (updLine != null) updLine.setText(m); if (size > 0) bar.setProgress((int) (have * 1000 / size)); }); }
    void updFetch(String url, long size, OutputStream out, MessageDigest md) throws Exception {   // a dropped connection goes on where it stopped
        long have = 0, shown = 0; byte[] b = new byte[1 << 18];
        for (int tries = 0; have < size && updRun; ) {
            java.net.HttpURLConnection c = null; final long from = have;
            try {
                c = (java.net.HttpURLConnection) new java.net.URL(url).openConnection(); c.setConnectTimeout(15000); c.setReadTimeout(20000); c.setRequestProperty("User-Agent", "MPN-Launcher"); c.setRequestProperty("Accept-Encoding", "identity"); if (have > 0) c.setRequestProperty("Range", "bytes=" + have + "-");
                int code = c.getResponseCode(); if (code != (have > 0 ? 206 : 200)) throw new java.io.IOException("the server answered " + code);
                try (InputStream in = c.getInputStream()) { int n; while (updRun && have < size && (n = in.read(b, 0, (int) Math.min(b.length, size - have))) > 0) { out.write(b, 0, n); md.update(b, 0, n); have += n;
                    long now = System.currentTimeMillis(); if (now - shown > 300) { shown = now; updSay("Downloading: " + mb(have) + " of " + mb(size) + "  (" + have * 100 / size + " %). Keep the headset on.", have, size); } } }
            } catch (java.io.IOException e) { log("Update: connection lost at " + mb(have) + ": " + e); }
            finally { if (c != null) c.disconnect(); }
            if (have < size && updRun) { if (have > from) tries = 0; if (++tries > 6) throw new java.io.IOException("no connection"); updSay("Waiting for the internet... " + mb(have) + " of " + mb(size), have, size); Thread.sleep(2500); }
        }
    }
    static String hex(byte[] h) { StringBuilder x = new StringBuilder(); for (byte q : h) x.append(String.format("%02x", q)); return x.toString(); }
    interface Step { boolean at(long have); }
    static final class Delta {   // tools: mpn_delta.py. gzip of "MPND1", old size, new size, then 1 = copy (offset, length) from the old APK, 2 = new bytes (length, data), 0 = end
        static long apply(File old, InputStream patch, OutputStream out, MessageDigest md, Step st) throws java.io.IOException {
            java.io.DataInputStream in = new java.io.DataInputStream(new java.io.BufferedInputStream(new java.util.zip.GZIPInputStream(patch, 1 << 16), 1 << 16)); byte[] m = new byte[5], b = new byte[1 << 18]; in.readFully(m); if (!"MPND1".equals(new String(m, "US-ASCII"))) throw new java.io.IOException("not a patch");
            long oldSize = in.readLong(), newSize = in.readLong(), have = 0; if (old.length() != oldSize) throw new java.io.IOException("the installed APK is another file (" + old.length() + ")");
            try (java.io.RandomAccessFile f = new java.io.RandomAccessFile(old, "r")) {
                for (;;) { int op = in.readByte(); if (op == 0) break; long off = op == 1 ? in.readLong() : 0, len = in.readLong(); if (op != 1 && op != 2 || len < 0 || have + len > newSize || off < 0 || off + (op == 1 ? len : 0) > oldSize) throw new java.io.IOException("a damaged patch"); if (op == 1) f.seek(off);
                    while (len > 0) { int n = (int) Math.min(b.length, len); if (op == 1) f.readFully(b, 0, n); else in.readFully(b, 0, n); out.write(b, 0, n); md.update(b, 0, n); len -= n; have += n; if (!st.at(have)) return have; } }
            }
            if (have != newSize) throw new java.io.IOException("a short patch"); return have;
        }
    }
    String updLoad(String apk, String hash, long size, String pat, String patHash, long patSize) {   // null = handed to the installer, otherwise what went wrong
        android.content.pm.PackageInstaller pi = getPackageManager().getPackageInstaller(); int id = -1; String fail = null; final long t0 = System.currentTimeMillis(); File pf = new File(getCacheDir(), "update.mpnd");
        try {
            for (android.content.pm.PackageInstaller.SessionInfo o : pi.getMySessions()) try { pi.abandonSession(o.getSessionId()); } catch (Exception e) {}   // a download left unfinished
            if (pat != null) { log("Update: downloading the changes " + pat + " (" + mb(patSize) + ")"); MessageDigest pm = MessageDigest.getInstance("SHA-256"); try (OutputStream o = new FileOutputStream(pf)) { updFetch(pat, patSize, o, pm); } if (!updRun) return "The update was cancelled."; if (!hex(pm.digest()).equals(patHash)) return "the patch is damaged"; }
            android.content.pm.PackageInstaller.SessionParams sp = new android.content.pm.PackageInstaller.SessionParams(android.content.pm.PackageInstaller.SessionParams.MODE_FULL_INSTALL); sp.setAppPackageName(getPackageName()); sp.setSize(size); id = pi.createSession(sp);
            try (android.content.pm.PackageInstaller.Session se = pi.openSession(id)) {
                MessageDigest md = MessageDigest.getInstance("SHA-256");
                try (OutputStream out = se.openWrite("base.apk", 0, size)) {
                    if (pat == null) { log("Update: downloading " + apk + " (" + mb(size) + ")"); updFetch(apk, size, out, md); }
                    else { final long[] shown = {0}; try (InputStream in = new FileInputStream(pf)) { Delta.apply(new File(getApplicationInfo().sourceDir), in, out, md, have -> { long now = System.currentTimeMillis(); if (now - shown[0] > 300) { shown[0] = now; updSay("Preparing the new version: " + have * 100 / size + " %. Keep the headset on.", have, size); } return updRun; }); } }
                    if (updRun) { updSay("Checking the new version...", size, size); se.fsync(out); }
                }
                String got = updRun ? hex(md.digest()) : "";
                if (!updRun) fail = "The update was cancelled.";
                else if (!got.equals(hash)) { log("Update: checksum " + got + ", expected " + hash); fail = "The downloaded file is damaged. Try again."; }
                else {
                    log("Update: ready and checked in " + (System.currentTimeMillis() - t0) / 1000 + " s" + (pat == null ? "" : " (MPVR_UPDATE_DELTA_1175)") + ", handing it to the installer"); updSay(Settings.canDrawOverlays(this) ? "Confirm the installation. MP:N closes and opens again by itself." : "Confirm the installation. MP:N closes, then start it again.", size, size);
                    final String act = getPackageName() + ".UPDATE_1173"; ui.post(() -> updListen(act)); Thread.sleep(200);
                    android.app.PendingIntent w = android.app.PendingIntent.getBroadcast(this, 1173, new Intent(act).setPackage(getPackageName()), android.app.PendingIntent.FLAG_UPDATE_CURRENT | (Build.VERSION.SDK_INT >= 31 ? 0x02000000 /* FLAG_MUTABLE: the installer adds its answer */ : 0));
                    se.commit(w.getIntentSender()); id = -1;
                }
            }
        } catch (Exception e) { log("Update failed: " + e); fail = "The update did not finish (" + e.getClass().getSimpleName() + "). Try again."; }
        finally { pf.delete(); }
        if (fail != null && id >= 0) try { pi.abandonSession(id); } catch (Exception e) {}
        return fail;
    }
    void updListen(String act) {   // the installer's answer: first "ask the user", later the result
        if (updRecv != null) return;
        updRecv = new android.content.BroadcastReceiver() { @Override public void onReceive(android.content.Context c, Intent i) {
            int st = i.getIntExtra(android.content.pm.PackageInstaller.EXTRA_STATUS, -999); String m = i.getStringExtra(android.content.pm.PackageInstaller.EXTRA_STATUS_MESSAGE); log("Update: the installer says " + st + (m == null ? "" : " " + m));
            if (st == android.content.pm.PackageInstaller.STATUS_PENDING_USER_ACTION) { Intent ask = i.getParcelableExtra(Intent.EXTRA_INTENT); try { ask.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK); startActivity(ask); } catch (Exception e) { log("Update: cannot show the installer: " + e); updEnd("The headset did not show the installer."); } }
            else if (st == android.content.pm.PackageInstaller.STATUS_FAILURE_ABORTED) updEnd("The installation was not confirmed.");
            else if (st != android.content.pm.PackageInstaller.STATUS_SUCCESS) updEnd("The installation failed (" + st + ").");
        } };
        android.content.IntentFilter f = new android.content.IntentFilter(act); if (Build.VERSION.SDK_INT >= 33) registerReceiver(updRecv, f, 4 /* RECEIVER_NOT_EXPORTED */); else registerReceiver(updRecv, f);
    }
    void updEnd(String why) { updRun = false; busy = false; updLine = null; bar.setVisibility(View.GONE); getWindow().clearFlags(android.view.WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON); log("Update: " + why); go.setEnabled(true); play.setEnabled(true); render(); showUpdate(why); }
    @Override protected void onDestroy() { updRun = false; if (updRecv != null) try { unregisterReceiver(updRecv); } catch (Exception e) {} super.onDestroy(); }
    public static class Restart extends android.content.BroadcastReceiver {   // MPVR_RESTART_1180: Android calls this in the new version right after an update; only when MP:N installed it itself
        @Override public void onReceive(android.content.Context c, Intent i) {
            if (!Intent.ACTION_MY_PACKAGE_REPLACED.equals(i.getAction())) return; String by = "?"; try { android.content.pm.PackageManager m = c.getPackageManager(); by = String.valueOf(Build.VERSION.SDK_INT >= 30 ? m.getInstallSourceInfo(c.getPackageName()).getInstallingPackageName() : m.getInstallerPackageName(c.getPackageName())); } catch (Exception e) {}
            final boolean own = c.getPackageName().equals(by); Log.i(TAG, "MPVR_RESTART_1180: a new version is in, installed by " + by + ", may open by itself: " + Settings.canDrawOverlays(c)); if (!own) return;
            try { c.startActivity(new Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_LAUNCHER).setClass(c, LauncherActivity.class).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK | Intent.FLAG_ACTIVITY_CLEAR_TASK)); } catch (Exception e) { Log.i(TAG, "MPVR_RESTART_1180: not opened: " + e); }
        }
    }
    // ---------- REPORT A PROBLEM (MPVR_REPORT_1179): only what the player ticks and the game's own log, and only after SEND ----------
    static final String[] REP_KEY = {"crash", "stereo", "body", "shaking", "weapons", "slow", "sound", "other"};
    static final String[] REP_TEXT = {"The game crashed or froze", "The picture is wrong: double, different in each eye, or black parts", "Max's body, arms or hands are wrong or missing", "People or objects are shaking", "Weapons, reloading or grabbing do not work", "The game is slow or stutters", "Sound, music or voices are wrong", "Something else"};
    LinearLayout repBox; boolean repView; volatile boolean repBusy; String repUrl = "", repNote = "", repState = ""; final boolean[] repTick = new boolean[8]; int repFound; String repWhat = "", repCounts = ""; long repStamp;
    static boolean repHost(String u) { try { Uri q = Uri.parse(u); return "https".equals(q.getScheme()) && "script.google.com".equals(q.getHost()) && q.getUserInfo() == null && q.getPort() == -1 && u.matches("https://script\\.google\\.com/macros/s/[A-Za-z0-9_-]+/exec"); } catch (Exception e) { return false; } }
    File repLog(boolean prev) { String n = prev ? "MaxPayneVR_log_previous.txt" : "MaxPayneVR_log.txt"; File a = new File(Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_DOWNLOADS), n), b = new File(root, n); return a.canRead() && a.length() > 0 && (!b.exists() || a.lastModified() >= b.lastModified()) ? a : b; }
    void repScan() {   // what went wrong in the last game, from its log and from Android
        repUrl = getSharedPreferences("report", 0).getString("url", ""); final long done = getSharedPreferences("report", 0).getLong("done", 0);
        new Thread(() -> {
            int crash = 0, stereo = 0, body = 0, shake = 0, slow = 0, play = 0; File f = repLog(false); long stamp = f.lastModified(); StringBuilder ex = new StringBuilder();
            try (java.io.BufferedReader r = new java.io.BufferedReader(new java.io.InputStreamReader(new FileInputStream(f), "UTF-8"))) { String l; while ((l = r.readLine()) != null) {
                if (l.contains("MPVR_CRASH_1160: THE GAME CRASHED")) crash++;
                else if (l.contains("MPVR_PROBLEM_1179: stereo")) stereo++; else if (l.contains("MPVR_PROBLEM_1179: body")) body++; else if (l.contains("MPVR_PROBLEM_1179: shaking")) shake++;
                else if (l.contains("MPVR_PERF_09543:") && l.endsWith("play")) { play++; java.util.regex.Matcher m = Pattern.compile("([0-9.]+) fps").matcher(l); if (m.find() && Double.parseDouble(m.group(1)) < 60.0) slow++; } } } catch (Exception e) {}
            if (Build.VERSION.SDK_INT >= 30) try { for (android.app.ApplicationExitInfo x : ((ActivityManager) getSystemService(ACTIVITY_SERVICE)).getHistoricalProcessExitReasons(null, 0, 8)) { if (x.getProcessName() != null && x.getProcessName().endsWith(":launcher")) continue; int why = x.getReason();
                ex.append(String.format(Locale.US, "exit %tF %<tT reason %d (4 crash, 5 native crash, 6 not responding, 3 low memory, 2 signal) status %d memory %d MB %s\n", x.getTimestamp(), why, x.getStatus(), x.getRss() / 1024, updText(x.getDescription(), 160)));
                if ((why == 4 || why == 5 || why == 6 || why == 3) && Math.abs(x.getTimestamp() - stamp) < 120000) crash = Math.max(crash, 1); } } catch (Throwable t) { ex.append("no exit list: ").append(t.getClass().getSimpleName()).append('\n'); }
            final boolean[] on = {crash > 0, stereo > 0, body > 0, shake > 1, false, slow > 5 && slow * 4 > play, false, false}; final String[] w = {"it crashed", "the picture was wrong", "Max's body was wrong", "something was shaking", "", "it was slow", "", ""}; StringBuilder s = new StringBuilder(); int n = 0; for (int i = 0; i < 8; i++) if (on[i]) { s.append(n++ > 0 ? ", " : "").append(w[i]); }
            final int fn = n; final String fs = s.toString(), fc = "crash " + crash + ", stereo " + stereo + ", body " + body + ", shaking " + shake + ", slow " + slow + " of " + play + " (5 s parts)\n" + ex;
            log("MPVR_REPORT_1179: the last game: crash " + crash + ", stereo " + stereo + ", body " + body + ", shaking " + shake + ", slow " + slow + " of " + play);
            ui.post(() -> { repFound = 0; repWhat = fs; repCounts = fc; repStamp = stamp; for (int i = 0; i < 8; i++) repTick[i] = false; log("MPVR_REPORT_QUIET_1238: nothing shown or ticked by itself (found " + fn + ": " + fs + "), only what the player reports"); repBar(); });   // MPVR_REPORT_QUIET_1238: the launcher never says by itself that there was a problem
        }, "report-scan").start();
    }
    void repBar() {   // the second row of the window
        if (isFinishing() || repBox == null) return; repBox.removeAllViews(); GradientDrawable g = new GradientDrawable(); g.setColor(repFound > 0 ? Color.rgb(140, 84, 10) : Color.rgb(34, 36, 43)); g.setCornerRadius(14); repBox.setBackground(g);
        LinearLayout t = new LinearLayout(this); t.setOrientation(LinearLayout.VERTICAL);
        if (repFound > 0) { t.addView(text("PROBLEM IN YOUR LAST GAME: " + repWhat, 18, Color.WHITE, true)); t.addView(text("Send a report, so it can be fixed. It takes two clicks.", 15, Color.rgb(255, 235, 205), false)); } else t.addView(text(repState.isEmpty() ? "Something went wrong in the game? Tell the author." : repState, 16, Color.rgb(215, 215, 220), false));
        repBox.addView(t, new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f));
        Button b = button(repView ? "Back" : "Report a problem", repFound > 0 ? Color.rgb(30, 120, 50) : Color.rgb(60, 62, 70)); b.setOnClickListener(v -> { repView = !repView; modsView = guideView = false; repBar(); render(); }); repBox.addView(b, lp(18, 0));
        if (repFound > 0 && !repView) { Button n = button("No", Color.rgb(60, 62, 70)); n.setOnClickListener(v -> { repDone(); repBar(); }); repBox.addView(n, lp(0, 0)); }
    }
    void repDone() { repFound = 0; getSharedPreferences("report", 0).edit().putLong("done", repStamp).apply(); }
    void renderReport() {
        list.addView(text("WHAT WENT WRONG?", 22, Color.rgb(200, 40, 40), true)); list.addView(text("Tick everything that fits, then select SEND.", 16, Color.rgb(235, 230, 220), false));
        for (int i = 0; i < REP_TEXT.length; i++) { final int k = i; CheckBox c = new CheckBox(this); c.setText(REP_TEXT[i]); c.setTextSize(18); c.setTextColor(Color.rgb(235, 230, 220)); c.setChecked(repTick[i]); c.setOnCheckedChangeListener((v, on) -> repTick[k] = on); list.addView(c); }
        final android.widget.EditText e = new android.widget.EditText(this); e.setHint("Where and when did it happen? (you can leave this empty)"); e.setText(repNote); e.setTextSize(16); e.setTextColor(Color.WHITE); e.setHintTextColor(Color.GRAY); e.setFilters(new android.text.InputFilter[]{new android.text.InputFilter.LengthFilter(1000)});
        e.addTextChangedListener(new android.text.TextWatcher() { public void beforeTextChanged(CharSequence s, int a, int b, int c) {} public void onTextChanged(CharSequence s, int a, int b, int c) {} public void afterTextChanged(android.text.Editable s) { repNote = s.toString(); } }); list.addView(e);
        Button b = button(repBusy ? "Sending..." : "Send", Color.rgb(30, 120, 50)); b.setEnabled(!repBusy); b.setOnClickListener(v -> repSend()); list.addView(b, lp(0, 14));
        list.addView(text("Sent to the author of MP:N: what you ticked and wrote, the game's log of your last two games (what the game did, headset model, its system version), and the version of MP:N. No name, account, pictures or sound. Nothing is sent before you select SEND.", 14, Color.rgb(160, 160, 165), false));
    }
    static void repRead(File f, int max, StringBuilder o) {   // a long log: its beginning (the headset, the settings) and its end
        o.append("\n===== ").append(f.getName()).append("  ").append(f.length()).append(" bytes =====\n"); if (!f.canRead()) { o.append("(not there)\n"); return; }
        try (java.io.RandomAccessFile r = new java.io.RandomAccessFile(f, "r")) { long n = r.length(); int head = (int) Math.min(n, max / 5); byte[] a = new byte[head]; r.readFully(a); StringBuilder t = new StringBuilder(new String(a, "UTF-8")); long from = Math.max(head, n - (max - head)); if (from > head) t.append("\n..... ").append(from - head).append(" bytes left out .....\n"); r.seek(from); a = new byte[(int) (n - from)]; r.readFully(a); t.append(new String(a, "UTF-8"));
            for (String l : t.toString().split("\n")) if (!l.contains("MPVR_MUSIC") && !l.contains("/music/")) o.append(l).append('\n'); } catch (Exception e) { o.append("(cannot read: ").append(e.getClass().getSimpleName()).append(")\n"); }   // the player's own songs stay private
    }
    void repSend() {
        if (repBusy) return; boolean any = !repNote.trim().isEmpty(); for (boolean q : repTick) any |= q; if (!any) { repState = "Tick what went wrong first."; repFound = 0; repBar(); return; }
        if (!repHost(repUrl)) { repState = "No connection to the report service. Check the internet and select Check for update."; repFound = 0; repBar(); log("Report: no address of the service yet"); return; }
        repBusy = true; repState = "Sending the report..."; repFound = 0; repBar(); render(); final StringBuilder kinds = new StringBuilder(); for (int i = 0; i < 8; i++) if (repTick[i]) kinds.append(kinds.length() > 0 ? "," : "").append(REP_KEY[i]); final String url = repUrl, note = repNote.trim(), ver = myVersion(), counts = repCounts;
        new Thread(() -> { String bad = "", id = ""; java.net.HttpURLConnection c = null;
            try {
                StringBuilder o = new StringBuilder("MP:N REPORT\nversion: " + ver + "\nheadset: " + Build.MODEL + " (" + Build.DEVICE + "), Android " + Build.VERSION.RELEASE + ", " + Build.DISPLAY + "\nproblems: " + kinds + "\nplayer: " + note.replace('\n', ' ') + "\nfound in the log: " + counts + "free space: " + mb(new StatFs(files.getPath()).getAvailableBytes()) + "\n");
                repRead(repLog(false), 6 << 20, o); repRead(repLog(true), 3 << 20, o); java.io.ByteArrayOutputStream z = new java.io.ByteArrayOutputStream(); try (java.util.zip.GZIPOutputStream g = new java.util.zip.GZIPOutputStream(z)) { g.write(o.toString().getBytes("UTF-8")); }
                org.json.JSONObject j = new org.json.JSONObject(); j.put("app", "mpn"); j.put("version", ver); j.put("headset", Build.MODEL); j.put("kinds", kinds.toString()); j.put("note", note); j.put("found", counts.split("\n")[0]); j.put("log", android.util.Base64.encodeToString(z.toByteArray(), android.util.Base64.NO_WRAP)); byte[] d = j.toString().getBytes("UTF-8");
                c = (java.net.HttpURLConnection) new java.net.URL(url).openConnection(); c.setConnectTimeout(15000); c.setReadTimeout(60000); c.setRequestMethod("POST"); c.setDoOutput(true); c.setInstanceFollowRedirects(false); c.setRequestProperty("User-Agent", "MPN-Launcher"); c.setRequestProperty("Content-Type", "application/json"); c.setFixedLengthStreamingMode(d.length); try (OutputStream w = c.getOutputStream()) { w.write(d); }
                int code = c.getResponseCode(); if (code == 302 || code == 303) { String l = c.getHeaderField("Location"); Uri q = Uri.parse(l == null ? "" : l); if (!"https".equals(q.getScheme()) || !"script.googleusercontent.com".equals(q.getHost())) throw new java.io.IOException("answer from elsewhere"); c.disconnect(); c = (java.net.HttpURLConnection) new java.net.URL(l).openConnection(); c.setConnectTimeout(15000); c.setReadTimeout(30000); code = c.getResponseCode(); }   // Google answers on its second address
                if (code != 200) bad = "the service answered " + code; else { java.io.ByteArrayOutputStream r = new java.io.ByteArrayOutputStream(); byte[] b = new byte[2048]; int n; try (InputStream in = c.getInputStream()) { while ((n = in.read(b)) > 0 && r.size() < 8192) r.write(b, 0, n); } org.json.JSONObject a = new org.json.JSONObject(r.toString("UTF-8")); if (a.optBoolean("ok")) id = updText(a.opt("id"), 24); else bad = updText(a.opt("error"), 80); }
                log("MPVR_REPORT_1179: " + (bad.isEmpty() ? "sent, " + (d.length >> 10) + " KB, number " + id : "not sent: " + bad));
            } catch (Exception e) { bad = "no connection (" + e.getClass().getSimpleName() + ")"; log("MPVR_REPORT_1179: not sent: " + e); } finally { if (c != null) c.disconnect(); }
            final String fb = bad, fi = id; ui.post(() -> { repBusy = false; if (fb.isEmpty()) { repDone(); repView = false; repNote = ""; java.util.Arrays.fill(repTick, false); repState = "The report was sent, thank you. Its number: " + fi; } else repState = "The report was not sent: " + fb + ". Try again."; repBar(); render(); });
        }, "report-send").start();
    }
    // ---------- layout ----------
    TextView text(String s, float sp, int color, boolean bold) { TextView t = new TextView(this); t.setText(s); t.setTextSize(sp); t.setTextColor(color); if (bold) t.setTypeface(Typeface.DEFAULT_BOLD); t.setPadding(0, 6, 0, 6); return t; }
    Button button(String s, int color) { Button b = new Button(this); b.setText(s); b.setTextSize(17); b.setSingleLine(true); b.setMinWidth(0); b.setMinimumWidth(0); b.setAllCaps(true);   /* MPVR_LAUNCHER_READ_DEV1492: one line */ b.setTextColor(Color.WHITE); GradientDrawable g = new GradientDrawable(); g.setColor(color); g.setCornerRadius(14); b.setBackground(g); b.setPadding(24, 16, 24, 16); return b; }
    LinearLayout.LayoutParams lw(float w) { LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, w); p.setMargins(0, 8, 14, 0); return p; }   /* MPVR_LAUNCHER_READ_DEV1492 */
    LinearLayout.LayoutParams lp(int l, int t) { LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.WRAP_CONTENT); p.setMargins(l, t, 18, 0); return p; }

    @Override protected void onCreate(Bundle b) {
        super.onCreate(b);
        files = getExternalFilesDir(null); root = new File(files, "maxpayne"); obbDir = getObbDir(); loc = new File(root, "localization");
        LinearLayout page = new LinearLayout(this); page.setOrientation(LinearLayout.VERTICAL); page.setPadding(48, 36, 48, 36); page.setBackgroundColor(Color.rgb(18, 19, 23));
        updBox = new LinearLayout(this); updBox.setOrientation(LinearLayout.HORIZONTAL); updBox.setGravity(Gravity.CENTER_VERTICAL); updBox.setPadding(24, 10, 10, 10); page.addView(updBox, new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT)); updBar("", 0);   /* MPVR_UPDATE_BAR_1172 */
        repBox = new LinearLayout(this); repBox.setOrientation(LinearLayout.HORIZONTAL); repBox.setGravity(Gravity.CENTER_VERTICAL); repBox.setPadding(24, 6, 10, 6); LinearLayout.LayoutParams rq = new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, LinearLayout.LayoutParams.WRAP_CONTENT); rq.setMargins(0, 10, 0, 0); page.addView(repBox, rq); if (UPDATE_URL.isEmpty()) repBox.setVisibility(View.GONE); repBar();   /* MPVR_REPORT_1179 */
        head = text("MAX PAYNE VR  -  SETUP", 30, Color.rgb(235, 230, 220), true); page.addView(head);
        TextView sub = text("Your own copy of Max Payne Mobile 1.7 (64-bit) and, if you like, a PC language pack. Nothing of the game or of a language comes with this app.", 16, Color.rgb(160, 160, 165), false); page.addView(sub);
        status = text("", 20, Color.rgb(235, 230, 220), true); page.addView(status);

        LinearLayout row = new LinearLayout(this); row.setOrientation(LinearLayout.HORIZONTAL);
        go = button("Install selected", Color.rgb(150, 25, 25)); go.setOnClickListener(v -> startWork());
        Button pick = button("Choose files...", Color.rgb(60, 62, 70)); pick.setOnClickListener(v -> pickFiles());
        access = button("Allow access to Download", Color.rgb(60, 62, 70)); access.setOnClickListener(v -> askAccess());
        Button rescan = button("Search again", Color.rgb(60, 62, 70)); rescan.setOnClickListener(v -> scan());
        modsBtn = button("Mods", Color.rgb(40, 70, 130)); modsBtn.setOnClickListener(v -> { modsView = !modsView; guideView = false; repView = false; repBar(); render(); });   /* MPVR_LAUNCHER_MODS_TAB_DEV1493 */
        play = button("PLAY", Color.rgb(30, 120, 50)); play.setOnClickListener(v -> startGame());
        stop = button("Stay here", Color.rgb(60, 62, 70)); stop.setOnClickListener(v -> cancelCountdown()); stop.setVisibility(View.GONE);
        LinearLayout row2 = new LinearLayout(this); row2.setOrientation(LinearLayout.HORIZONTAL);   /* MPVR_LAUNCHER_READ_DEV1492: two rows, every button on one line */
        row.addView(play, lw(1f)); row.addView(stop, lw(1f)); row.addView(go, lw(1f));
        row2.addView(pick, lw(1f)); row2.addView(rescan, lw(1f)); row2.addView(modsBtn, lw(1f)); guideBtn = button("Get 1.7", Color.rgb(40, 70, 130)); guideBtn.setOnClickListener(v -> { guideView = !guideView; modsView = false; repView = false; repBar(); render(); }); row2.addView(guideBtn, lw(1f));   /* MPVR_LAUNCHER_GUIDE_1135 */ if (needsAccess()) row2.addView(access, lw(1.4f));
        page.addView(row); page.addView(row2);

        bar = new ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal); bar.setMax(1000); bar.setVisibility(View.GONE); page.addView(bar, new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, 28));
        prog = text("", 16, Color.rgb(220, 200, 120), false); page.addView(prog);

        LinearLayout cols = new LinearLayout(this); cols.setOrientation(LinearLayout.HORIZONTAL);
        ScrollView left = new ScrollView(this); list = new LinearLayout(this); list.setOrientation(LinearLayout.VERTICAL); left.addView(list);
        logScroll = new ScrollView(this); logView = text("", 13, Color.rgb(170, 200, 170), false); logView.setTypeface(Typeface.MONOSPACE); logScroll.addView(logView); logScroll.setBackgroundColor(Color.rgb(10, 11, 13)); logScroll.setPadding(16, 10, 16, 10);
        cols.addView(left, new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.MATCH_PARENT, 1.6f));   /* MPVR_LAUNCHER_READ_DEV1492: the list wider than the log */
        cols.addView(logScroll, new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.MATCH_PARENT, 1f));
        page.addView(cols, new LinearLayout.LayoutParams(LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f));
        setContentView(page);
        try { head.setText("MAX PAYNE VR  -  SETUP   (" + getPackageManager().getPackageInfo(getPackageName(), 0).versionName + ")"); } catch (Exception e) {}
        log("MPVR launcher: game folder " + root.getPath());
        log("OBB folder " + obbDir.getPath());
        scan(); checkUpdate(); repScan();
    }

    @Override protected void onResume() { super.onResume(); if (updWait) { updWait = false; if (getPackageManager().canRequestPackageInstalls()) ui.postDelayed(this::updStart, 400); }   /* MPVR_UPDATE_SELF_1173 */ if (access != null && !needsAccess()) access.setVisibility(View.GONE); if (!busy && list != null && items.isEmpty()) scan(); }

    // ---------- log ----------
    void log(String s) { Log.i(TAG, s); ui.post(() -> { logView.append(s + "\n"); logScroll.post(() -> logScroll.fullScroll(View.FOCUS_DOWN)); }); }
    // called by the converter library (any thread)
    public void nativeLog(String s) { log("  " + s.replace("MPVR_PCLANG_DEV1441: ", "")); }
    public void nativeProgress(int pct, String what) { ui.post(() -> { bar.setVisibility(View.VISIBLE); bar.setProgress(pct * 10); prog.setText(progWhat + ": " + pct + " %   " + what); }); }

    static String mb(long b) { return String.format(Locale.US, "%.1f MB", b / 1048576.0); }

    // ---------- finding files ----------
    boolean needsAccess() { return Build.VERSION.SDK_INT >= 30 && !Environment.isExternalStorageManager(); }
    void askAccess() {
        try { startActivity(new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION, Uri.parse("package:" + getPackageName()))); }
        catch (Exception e) { try { startActivity(new Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION)); } catch (Exception e2) { log("Cannot open the permission page: " + e2); } }
        log("Allow 'access to all files' for this app, then come back: the Download folder is searched again.");
    }
    void pickFiles() {
        Intent i = new Intent(Intent.ACTION_OPEN_DOCUMENT); i.addCategory(Intent.CATEGORY_OPENABLE); i.setType("*/*"); i.putExtra(Intent.EXTRA_ALLOW_MULTIPLE, true);
        try { startActivityForResult(i, PICK); } catch (Exception e) { log("No file picker in this headset: " + e + ". Use 'Allow access to Download' instead."); }
    }
    @Override protected void onActivityResult(int req, int res, Intent d) {
        if (req >= PICK_MOD && req < PICK_MOD + MODS.length) { if (res == RESULT_OK && d != null && d.getData() != null) modChosen(req - PICK_MOD, d.getData()); return; }   /* MPVR_LAUNCHER_MODS_DEV1492 */
        if (req != PICK || res != RESULT_OK || d == null) return;
        List<Uri> us = new ArrayList<>(); if (d.getClipData() != null) for (int k = 0; k < d.getClipData().getItemCount(); k++) us.add(d.getClipData().getItemAt(k).getUri()); else if (d.getData() != null) us.add(d.getData());
        for (Uri u : us) { Item it = new Item(); it.uri = u; it.name = "?"; it.size = -1;
            try (Cursor c = getContentResolver().query(u, null, null, null, null)) { if (c != null && c.moveToFirst()) { it.name = c.getString(c.getColumnIndex(OpenableColumns.DISPLAY_NAME)); int si = c.getColumnIndex(OpenableColumns.SIZE); if (si >= 0) it.size = c.getLong(si); } } catch (Exception e) {}
            log("Chosen: " + it.name + " (" + (it.size >= 0 ? mb(it.size) : "size unknown") + ")");
            if (classify(it)) items.add(it); else log("  not an APK, an OBB or a language pack: ignored"); }
        render();
    }
    boolean classify(Item it) {
        String n = it.name.toLowerCase(Locale.US);
        if (n.endsWith(".apk")) { it.kind = 0; check(it); return true; }
        if (n.endsWith(".obb")) { it.kind = 1; check(it); return true; }
        if (czInstallerName(n) || (n.endsWith(".zip") && it.file != null && czInstallerCount(it.file) > 0)) { it.kind = 4; check(it); return true; }   // MPVR_CZ_INSTALLER_DEV1451
        if (n.endsWith(".zip") && (n.contains("czech") || n.contains("cestina") || n.contains("cs-cz"))) { it.kind = 3; check(it); return true; }   // MPVR_CZ_PACKS_DEV1450
        if (n.contains("remaster") || n.contains("anniversary") || n.startsWith("mp25")) return false;   /* MPVR_LAUNCHER_MODS_DEV1492: the Remaster is a mod (3. MODS), not a language pack */
        if (n.endsWith(".7z") || n.endsWith(".rar") || n.endsWith(".mpm") || (n.endsWith(".ras") && !n.startsWith("x_"))) {   /* MPVR_RAR_PACK_1120: + .rar */
            if (n.contains("textonly")) return false;
            it.kind = 2; check(it); return true; }
        return false;
    }
    // MPVR_CZ_INSTALLER_DEV1451: Max Payne CZ 1.00 (M.i.D. & Ajantis 2001): max-payne-cz-full.zip with MaxPayneCZ-GUI / Part1..3.exe, or the .exe files
    static boolean czInstallerName(String n) { return (n.endsWith(".exe") && n.startsWith("maxpaynecz")) || (n.endsWith(".zip") && (n.contains("max-payne-cz") || n.contains("maxpaynecz"))); }
    static boolean czExeEntry(String e) { String n = new File(e).getName().toLowerCase(Locale.US); return n.startsWith("maxpaynecz") && n.endsWith(".exe"); }
    static int czInstallerCount(File zip) { int n = 0; try (ZipFile z = new ZipFile(zip)) { for (Enumeration<? extends ZipEntry> e = z.entries(); e.hasMoreElements(); ) if (czExeEntry(e.nextElement().getName())) n++; } catch (Exception e) { return 0; } return n; }
    static int langOf(String name) {
        String n = name.toLowerCase(Locale.US);
        String[][] w = {{"en-us", "english"}, {"fr-fr", "french", "francais"}, {"es-es", "spanish", "espanol"}, {"it-it", "italian", "italiano"}, {"ru-ru", "russian"}, {"ja-jp", "japanese"}, {"de-de", "german", "deutsch"}};
        for (int l = 0; l < w.length; l++) for (String s : w[l]) if (n.contains(s)) return l;
        return -1;
    }
    static String otherLang(String name) { String n = name.toLowerCase(Locale.US); for (String s : new String[]{"polish", "czech", "portuguese", "brazil", "hungarian", "turkish", "chinese", "korean"}) if (n.contains(s)) return s.substring(0, 1).toUpperCase(Locale.US) + s.substring(1); return ""; }

    void check(Item it) {   // runs on the scan thread; a picked file (uri) is checked after it is copied
        if (it.kind == 0) {
            if (it.file == null) { it.ok = true; it.verdict = "checked after copying"; return; }
            String sha = apkLibSha(it.file);
            if (sha == null) { it.ok = false; it.verdict = "not a Max Payne APK (no " + LIB_ENTRY + ")"; }
            else if (sha.equals(LIB_SHA)) { it.ok = true; it.verdict = "Max Payne Mobile 1.7, 64-bit: OK (library SHA-256 matches)"; }
            else { it.ok = false; it.verdict = "another version of Max Payne (library " + sha.substring(0, 12) + "...): the game needs 1.7 64-bit"; }
        } else if (it.kind == 1) {
            if (!OBB_NAME.matcher(it.name).matches()) { it.ok = true; it.verdict = "name is not main.<number>.com.rockstar.maxpayne.obb: checked by the game"; }
            else { it.ok = true; it.verdict = "Max Payne OBB: OK"; }
            if (it.file != null) { try (ZipFile z = new ZipFile(it.file)) { int n = 0; for (Enumeration<? extends ZipEntry> e = z.entries(); e.hasMoreElements(); e.nextElement()) n++; it.verdict += " (" + n + " files inside)"; } catch (Exception e) { it.verdict += " (not a zip: the game will check it)"; } }
        } else if (it.kind == 4) {   // MPVR_CZ_INSTALLER_DEV1451
            it.ok = true; it.langWord = "Czech"; int k = it.file != null && it.name.toLowerCase(Locale.US).endsWith(".zip") ? czInstallerCount(it.file) : -1;
            if (k == 0) { it.ok = false; it.verdict = "no MaxPayneCZ-*.exe inside: not the Czech installers"; }
            else it.verdict = "Czech translation Max Payne CZ 1.00 (installers" + (k > 0 ? ", " + k + " inside" : "") + "): read here without running them -> texts, comics, HUD and fonts in CESTINA (voices English)";
        } else if (it.kind == 3) {   // MPVR_CZ_PACKS_DEV1450: a Czech VR pack (subtitles and / or comics), unpacked into localization/cs-CZ
            it.ok = true; it.langWord = "Czech"; it.verdict = "Czech VR pack (" + (it.name.toLowerCase(Locale.US).contains("comic") ? "comics" : it.name.toLowerCase(Locale.US).contains("subtit") ? "subtitles" : "subtitles / comics") + "): unpacked into localization/cs-CZ";
        } else {
            it.lang = langOf(it.name); String other = otherLang(it.name);
            if (it.lang > 0) { it.ok = true; it.langWord = LANG[it.lang]; it.verdict = LANG[it.lang] + " language pack: texts, comics and voices"; }
            else if (!other.isEmpty()) { it.ok = false; it.langWord = other; it.verdict = other + ": the mobile game has no " + other + " slot yet (comes in a later version)"; }
            else { it.ok = false; it.verdict = "language not recognised from the name (put e.g. 'Russian' in the file name)"; }
        }
    }
    static String apkLibSha(File f) {
        try (ZipFile z = new ZipFile(f)) { ZipEntry e = z.getEntry(LIB_ENTRY); if (e == null) return null; MessageDigest md = MessageDigest.getInstance("SHA-256");
            try (InputStream in = z.getInputStream(e)) { byte[] b = new byte[1 << 16]; int n; while ((n = in.read(b)) > 0) md.update(b, 0, n); }
            StringBuilder s = new StringBuilder(); for (byte x : md.digest()) s.append(String.format("%02x", x)); return s.toString(); }
        catch (Exception e) { return null; }
    }

    void scan() {
        if (busy) return; busy = true; cancelCountdown(); status.setText("Searching..."); items.clear(); list.removeAllViews();
        new Thread(() -> {
            List<File> dirs = new ArrayList<>(); File dl = Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_DOWNLOADS);
            if (!needsAccess()) { dirs.add(dl); dirs.add(Environment.getExternalStorageDirectory()); }
            log("Searching " + (needsAccess() ? "(no access to Download yet: use 'Allow access to Download' or 'Choose files...')" : dl.getPath() + " and its folders") + " ...");
            List<File> found = new ArrayList<>(); for (File d : dirs) walk(d, d.equals(dl) ? 3 : 1, found);
            for (File f : found) { Item it = new Item(); it.file = f; it.name = f.getName(); it.size = f.length(); if (classify(it)) { items.add(it); log("Found " + f.getPath() + "  " + mb(it.size) + "  -> " + it.verdict); } }
            busy = false; ui.post(this::render);
        }).start();
    }
    void walk(File d, int depth, List<File> out) {
        File[] fs = d.listFiles(); if (fs == null) return;
        for (File f : fs) { if (f.getName().startsWith(".") || f.getName().equals("Android")) continue;
            if (f.isDirectory()) { if (depth > 1) walk(f, depth - 1, out); }
            else { String n = f.getName().toLowerCase(Locale.US); if ((n.endsWith(".apk") || n.endsWith(".obb") || n.endsWith(".7z") || n.endsWith(".rar") || n.endsWith(".mpm") || czInstallerName(n) || (n.endsWith(".zip") && (n.contains("czech") || n.contains("cestina") || n.contains("cz")))) && !out.contains(f)) out.add(f); } }
    }

    // ---------- the state of the game folder ----------
    boolean gameInstalled() { return new File(root, "x_data.ras").exists() && new File(root, "libMaxPayne.so").exists(); }
    boolean copiedApk() { File[] fs = files.listFiles(); if (fs != null) for (File f : fs) if (f.getName().toLowerCase(Locale.US).endsWith(".apk")) return true; return false; }
    boolean copiedObb() { File[] fs = obbDir.listFiles(); if (fs != null) for (File f : fs) if (f.getName().toLowerCase(Locale.US).endsWith(".obb")) return true; fs = files.listFiles(); if (fs != null) for (File f : fs) if (f.getName().toLowerCase(Locale.US).endsWith(".obb")) return true; return false; }
    boolean czReady(Item it) { File cz = new File(loc, "cs-CZ"); return it.name.toLowerCase(Locale.US).contains("comic") ? new File(cz, "mpvr_comic_cz/NOTICE.txt").exists() : new File(cz, "subtitles.tsv").length() > 0; }   // MPVR_CZ_PACKS_DEV1450
    boolean langReady(int l) { if (l == 7) return new File(root, RAS[7]).length() > 0; return l > 0 && new File(root, RAS[l]).length() > 0 && new File(root, MSF[l]).length() > 0; }   // DEV1451: Czech = the English slot pack

    void renderMods() {   /* MPVR_LAUNCHER_MODS_TAB_DEV1493: the MODS tab: every supported mod, its page, CHOOSE FILE and a tick */
        list.addView(text("MODS - supported by this game", 22, Color.rgb(200, 40, 40), true));   /* MPVR_LAUNCHER_MODS_DEV1492 */
        list.addView(text("Download the mod from its page (tap its name), then CHOOSE FILE: it is installed at once. Mods are not part of this app.", 15, Color.rgb(160, 160, 165), false));
        for (int m = 0; m < MODS.length; m++) { final int mm = m; LinearLayout r = new LinearLayout(this); r.setOrientation(LinearLayout.HORIZONTAL); r.setGravity(Gravity.CENTER_VERTICAL); r.setPadding(0, 6, 0, 6);
            TextView t = text(MODS[m][0] + " - " + MODS[m][1], 16, Color.rgb(120, 170, 255), true); t.setPaintFlags(t.getPaintFlags() | android.graphics.Paint.UNDERLINE_TEXT_FLAG); t.setOnClickListener(v -> openUrl(MODS[mm][1]));
            Button c = button("Choose file", Color.rgb(60, 62, 70)); c.setTextSize(15); c.setOnClickListener(v -> pickMod(mm));
            final boolean has = modInstalled(m); TextView ok = text(has ? "\u2714" : "\u2610", 30, has ? Color.rgb(90, 210, 110) : Color.rgb(110, 110, 115), true); ok.setPadding(18, 0, 6, 0);
            r.addView(t, new LinearLayout.LayoutParams(0, LinearLayout.LayoutParams.WRAP_CONTENT, 1f)); r.addView(c, lp(12, 0)); r.addView(ok); list.addView(r);
            if (has) { final boolean on = modOn(m); LinearLayout r2 = new LinearLayout(this); r2.setOrientation(LinearLayout.HORIZONTAL); r2.setGravity(Gravity.CENTER_VERTICAL);   /* MPVR_LAUNCHER_MOD_ONOFF_DEV1496 */
                Button sw = button(on ? "ON" : "OFF", on ? Color.rgb(30, 120, 50) : Color.rgb(90, 40, 40)); sw.setTextSize(15); sw.setOnClickListener(v -> { setModOn(mm, !modOn(mm)); render(); });
                r2.addView(sw, lp(24, 0)); r2.addView(text("  " + (on ? "used by the game: " : "switched off: ") + MODS[m][2], 14, on ? Color.rgb(120, 200, 120) : Color.GRAY, false)); list.addView(r2); } }
        list.addView(text("Space free in the headset: " + mb(new StatFs(files.getPath()).getAvailableBytes()), 15, Color.GRAY, false));
    }
    // ---------- MPVR_LAUNCHER_GUIDE_1135: how to get the player's own copy of 1.7 from an older Android device ----------
    boolean guideView; Button guideBtn;
    // "#" a heading, ">" a command for the PC, anything else plain text
    static final String[] GUIDE = {
        "#HOW TO GET MAX PAYNE MOBILE 1.7 (64-BIT)", "From Google Play, on an older phone or tablet. Use only your own copy and do not share the game files.",
        "#You need", "- a 64-bit device with Android 11 or older (recommended) and about 3 GB of free space\n- the Google account that owns the game\n- a PC, a USB cable and SDK Platform-Tools (adb) from developer.android.com",
        "#1. Install the game", "1. On the older device, sign in to the Google account that owns the game.\n2. In Google Play find Max Payne Mobile by Rockstar Games.\n3. Tap the three dots in the corner and untick 'Enable auto update'.\n4. Tap Install. If 1.7 is already there, do not tap Update.\n5. Start the game once, so it downloads its data (OBB).",
        "#2. Check the version", "Settings > Apps > Max Payne.\n- 1.7: go on.\n- 2.1.131: that device gets only the new version. MP:N needs 1.7, use an older device.",
        "#3. Connect the device to the PC", "1. Settings > About phone: tap 'Build number' 7 times.\n2. Turn on 'USB debugging' in Developer options.\n3. Connect the cable, open PowerShell in the platform-tools folder, run this and accept the question on the device:", ">.\\adb devices",
        "#4. Back up the APK and the OBB", "Find the APK:", ">.\\adb shell pm path com.rockstar.maxpayne", "Copy it (put in your own path, without 'package:'):", ">.\\adb pull \"/data/app/YOUR_PATH/base.apk\" maxpayne-1.7.apk", "Copy the OBB folder:", ">.\\adb pull /sdcard/Android/obb/com.rockstar.maxpayne",
        "#5. Copy both files to this headset", "Connect the headset to the PC (developer mode on) and allow USB debugging. Both files go straight into Download, not into a subfolder. NUMBER = the number in your file's name; do not rename the .obb file.", ">.\\adb push maxpayne-1.7.apk /sdcard/Download/", ">.\\adb push \"com.rockstar.maxpayne/main.NUMBER.com.rockstar.maxpayne.obb\" /sdcard/Download/",
        "Then here: 'Setup', 'Allow access to Download' (if shown), 'Search again', 'Install selected', 'PLAY'.",
        "#Common problems", "- The APK is not the 64-bit one: the older device is probably 32-bit, use a 64-bit one.\n- The APK is found, the .obb is not: it must be directly in Download and keep its name.\n- The game on the older device downloads its data again: the .obb must be directly in Android/obb/com.rockstar.maxpayne.\n- Licence error on the older device: use the account that bought the game." };
    void renderGuide() {
        for (String s : GUIDE) { char c = s.charAt(0);
            if (c == '#') list.addView(text(s.substring(1), s == GUIDE[0] ? 22 : 19, Color.rgb(200, 40, 40), true));
            else if (c == '>') { TextView t = text(s.substring(1), 15, Color.rgb(170, 200, 170), false); t.setTypeface(Typeface.MONOSPACE); t.setBackgroundColor(Color.rgb(10, 11, 13)); t.setPadding(14, 8, 14, 8); list.addView(t); }
            else list.addView(text(s, 16, Color.rgb(220, 218, 210), false)); } }

    void render() {
        list.removeAllViews();
        if (modsBtn != null) modsBtn.setText(modsView ? "Setup" : "Mods");
        if (guideBtn != null) guideBtn.setText(guideView ? "Setup" : "Get 1.7");
        if (repView) { renderReport(); buttons(); return; }   /* MPVR_REPORT_1179 */
        if (guideView) { renderGuide(); buttons(); return; }   /* MPVR_LAUNCHER_GUIDE_1135 */
        if (modsView) { renderMods(); buttons(); return; }   /* MPVR_LAUNCHER_MODS_TAB_DEV1493 */
        boolean inst = gameInstalled();
        list.addView(text("1. GAME FILES", 22, Color.rgb(200, 40, 40), true));
        if (inst) list.addView(text("Installed: Max Payne Mobile 1.7 is unpacked in " + root.getPath(), 16, Color.rgb(120, 200, 120), false));
        else if (copiedApk() && copiedObb()) list.addView(text("APK and OBB are in place: the game unpacks them when it starts (about 2 minutes, once).", 16, Color.rgb(220, 200, 120), false));
        else { list.addView(text("Needed: Max Payne Mobile 1.7 APK (64-bit) and its OBB (main.<number>.com.rockstar.maxpayne.obb). Copy them to the headset's Download folder (SideQuest, a cable or a browser), then 'Search again' - or 'Choose files...'.", 16, Color.rgb(220, 200, 120), false));
            list.addView(text("No 1.7 files yet? Select 'Get 1.7' above: how to install and back up your own copy, step by step.", 16, Color.rgb(120, 170, 255), true)); }
        boolean any = false;
        for (Item it : items) if (it.kind < 2) { any = true; addRow(it, !inst); }
        if (!any && !inst) list.addView(text("(no APK or OBB found)", 15, Color.GRAY, false));

        list.addView(text("2. LANGUAGE", 22, Color.rgb(200, 40, 40), true));   /* MPVR_LAUNCHER_LANG_SETUP_DEV1496: only the installed languages; new ones come from MODS */
        langPick = new RadioGroup(this); int sel = readSelected();
        list.addView(text("Game language at the next start (more languages: MODS):", 17, Color.rgb(235, 230, 220), true));
        for (int l = 0; l < CODE.length; l++) if (l == 0 || l == 7 || langReady(l)) { RadioButton r = new RadioButton(this); r.setText(LANG[l] + (l == 0 ? "" : l == 7 ? (langReady(7) ? "   \u2714 titulky + komiks, texty" : "   \u2714 titulky (komiks a texty: MODS > \u010ce\u0161tina Full)") : "   \u2714 installed"));   /* MPVR_CZECH_1117 */ r.setTextSize(17); r.setTextColor(Color.rgb(235, 230, 220)); r.setId(1000 + l); langPick.addView(r); if (l == sel) r.setChecked(true); }
        langPick.setOnCheckedChangeListener((g, id) -> selectLanguage(id - 1000));
        list.addView(langPick);
        list.addView(text("Space free in the headset: " + mb(new StatFs(files.getPath()).getAvailableBytes()), 15, Color.GRAY, false));

        buttons();
    }
    void buttons() {
        boolean inst = gameInstalled();
        boolean work = false; for (Item it : items) if (it.box != null && it.box.isChecked()) work = true;
        if (work) cancelCountdown();
        go.setEnabled(work); go.setAlpha(work ? 1f : 0.4f);
        boolean ready = inst || (copiedApk() && copiedObb());
        play.setEnabled(ready); play.setAlpha(ready ? 1f : 0.4f);
        status.setText(ready ? (work ? "Ready to play. New files found: tick what to install." : "Ready to play.") : "Game files missing: see 1.");
        /* MPVR_LAUNCHER_NO_AUTOSTART_DEV1495: the game starts only with PLAY (no countdown) */
    }
    void addRow(Item it, boolean wanted) {
        LinearLayout r = new LinearLayout(this); r.setOrientation(LinearLayout.VERTICAL); r.setPadding(0, 4, 0, 8);
        CheckBox c = new CheckBox(this); c.setText((it.kind == 0 ? "APK  " : it.kind == 1 ? "OBB  " : it.kind == 3 ? "CZECH  " : it.kind == 4 ? "CESTINA  " : "LANGUAGE  ") + it.name + "   " + (it.size >= 0 ? mb(it.size) : "")); c.setTextSize(17); c.setTextColor(Color.rgb(235, 230, 220));
        c.setChecked(it.ok && (it.want != null ? it.want : wanted)); c.setEnabled(it.ok); c.setOnCheckedChangeListener((v, on) -> { it.want = on; buttons(); });
        it.box = c; r.addView(c);
        String where = it.file != null ? it.file.getParent() : "chosen with the file picker";
        String dest = it.kind == 0 ? new File(files, "original-1.7.apk").getPath() : it.kind == 1 ? new File(obbDir, it.name).getPath() : it.kind == 4 ? new File(loc, "cs-CZ/x_english.ras").getPath() : new File(loc, it.name).getPath();
        r.addView(text("   " + it.verdict, 14, it.ok ? Color.rgb(120, 200, 120) : Color.rgb(230, 110, 90), false));
        r.addView(text("   from " + where + "\n   to   " + dest, 13, Color.GRAY, false));
        list.addView(r);
    }

    // ---------- language choice: the game reads localization/.mpvr_select.txt at its next start (MPVR_PCLANG_DEV1441 pclang_launcher) ----------
    int readSelected() { try (FileInputStream in = new FileInputStream(new File(loc, ".mpvr_select.txt"))) { byte[] b = new byte[16]; int n = in.read(b); String c = new String(b, 0, Math.max(0, n)).trim(); for (int l = 0; l < CODE.length; l++) if (CODE[l].equals(c)) return l; } catch (Exception e) {} return -1; }
    void selectLanguage(int l) {
        loc.mkdirs(); try (FileOutputStream o = new FileOutputStream(new File(loc, ".mpvr_select.txt"))) { o.write((CODE[l] + "\n").getBytes()); } catch (Exception e) { log("Cannot save the language choice: " + e); return; }
        log("Game language at the next start: " + LANG[l] + " (" + CODE[l] + ")"); restartGame = true;
    }

    // ---------- installing ----------
    void startWork() {
        if (busy) return; cancelCountdown(); final List<Item> todo = new ArrayList<>(); for (Item it : items) if (it.box != null && it.box.isChecked()) todo.add(it);
        if (todo.isEmpty()) return; runWork(todo); }
    void runWork(final List<Item> todo) {   /* MPVR_LAUNCHER_CZ_MOD_DEV1494: also one file from the MODS tab at once */
        if (busy || todo.isEmpty()) return; cancelCountdown(); busy = true; go.setEnabled(false); play.setEnabled(false); bar.setVisibility(View.VISIBLE);
        new Thread(() -> {
            int okN = 0;
            boolean cz = false; for (Item it : todo) { if (install(it)) { okN++; restartGame = true; if (it.kind == 4) cz = true; } }
            if (cz && !convertCz()) okN--;   // MPVR_CZ_INSTALLER_DEV1451: one conversion of all the Czech installers
            final int ok2 = okN; busy = false;
            ui.post(() -> { bar.setVisibility(View.GONE); prog.setText(""); log("Done: " + ok2 + " of " + todo.size() + " installed."); scan(); });
        }).start();
    }
    boolean install(Item it) {
        File dest = it.kind == 0 ? new File(files, "original-1.7.apk") : it.kind == 1 ? new File(obbDir, it.name) : it.kind == 4 ? new File(loc, "cs-CZ/" + it.name) : new File(loc, it.name);
        dest.getParentFile().mkdirs();
        long free = new StatFs(dest.getParentFile().getPath()).getAvailableBytes();
        long need = Math.max(0, it.size) + (it.kind == 2 ? Math.max(0, it.size) * 2 + (600L << 20) : (200L << 20));
        log("");
        log((it.kind == 0 ? "APK" : it.kind == 1 ? "OBB" : it.kind == 3 ? "CZECH PACK" : it.kind == 4 ? "CZECH TRANSLATION (INSTALLERS)" : "LANGUAGE PACK") + ": " + it.name);
        if (it.size > 0 && free < need) { log("  NOT ENOUGH SPACE: needs " + mb(need) + ", free " + mb(free)); return false; }
        if (it.kind == 0) { File[] old = files.listFiles(); if (old != null) for (File f : old) if (f.getName().toLowerCase(Locale.US).endsWith(".apk") && !f.equals(dest)) { log("  removing the older copy " + f.getName()); f.delete(); } }
        if (!copy(it, dest)) return false;
        if (it.kind == 0 && it.file == null) {   // picked APK: check the copy
            String sha = apkLibSha(dest);
            if (!LIB_SHA.equals(sha)) { log("  REJECTED: " + (sha == null ? "not a Max Payne APK" : "not Max Payne Mobile 1.7 64-bit (library " + sha.substring(0, 12) + "...)") + "; the copy is deleted"); dest.delete(); return false; }
            log("  checked: Max Payne Mobile 1.7, 64-bit (library SHA-256 matches)"); }
        if (it.kind == 3) return unzipCz(dest);   // MPVR_CZ_PACKS_DEV1450
        if (it.kind == 4) return dest.getName().toLowerCase(Locale.US).endsWith(".zip") ? unzipCzExe(dest) : true;   // MPVR_CZ_INSTALLER_DEV1451: converted after all copies
        if (it.kind < 2) { log(gameInstalled() ? "  in place. The game is already unpacked: these files are only used if it is installed again." : "  in place. The game unpacks it at its next start (once, about 2 minutes)."); return true; }
        // a language pack: converted here when the game's own files are already unpacked; otherwise the game converts it at its start
        int l = langOf(it.name);
        if (l <= 0) return true;
        File baseRas = new File(root, "x_english.ras"), mainMsf = new File(root, "MaxPayneSoundsv2.msf");
        if (!baseRas.exists() || !mainMsf.exists()) { log("  copied. The game is not unpacked yet: the pack is converted when the game starts (about 20 s, once)."); selectLanguage(l); return true; }
        if (!s_lib) { log("  copied. The converter is missing here: the game converts it at its start."); selectLanguage(l); return true; }
        log("  converting for the game: texts, comics and fonts -> " + RAS[l] + ", voices -> " + MSF[l]);
        long t0 = System.currentTimeMillis();
        boolean ok = nativeConvert(dest.getPath(), baseRas.getPath(), mainMsf.getPath(), new File(root, RAS[l]).getPath(), new File(root, MSF[l]).getPath(), loc.getPath(), this);
        if (!ok) { log("  CONVERSION FAILED (see the lines above). The game starts in English."); return false; }
        log(String.format(Locale.US, "  converted in %.1f s: %s (%s) and %s (%s)", (System.currentTimeMillis() - t0) / 1000.0, RAS[l], mb(new File(root, RAS[l]).length()), MSF[l], mb(new File(root, MSF[l]).length())));
        log("  the pack " + it.name + " can now be deleted (" + mb(dest.length()) + "); it stays in " + loc.getPath() + " until you delete it.");
        selectLanguage(l); return true;
    }
    // MPVR_CZ_INSTALLER_DEV1451: the installers out of the zip into localization/cs-CZ (only MaxPayneCZ-*.exe; nothing is run)
    boolean unzipCzExe(File zip) {
        File cz = new File(loc, "cs-CZ"); int n = 0;
        try (ZipFile z = new ZipFile(zip)) { for (Enumeration<? extends ZipEntry> e = z.entries(); e.hasMoreElements(); ) { ZipEntry ze = e.nextElement(); if (ze.isDirectory() || !czExeEntry(ze.getName())) continue;
                File out = new File(cz, new File(ze.getName()).getName()), part = new File(out.getPath() + ".part");
                try (InputStream in = z.getInputStream(ze); OutputStream o = new FileOutputStream(part)) { byte[] b = new byte[1 << 16]; int r; while ((r = in.read(b)) > 0) o.write(b, 0, r); }
                out.delete(); if (!part.renameTo(out)) { log("  UNPACK FAILED: " + out.getName()); return false; } log("  installer " + out.getName() + " (" + mb(out.length()) + ")"); n++; } }
        catch (Exception ex) { log("  UNPACK FAILED: " + ex.getMessage()); return false; }
        zip.delete(); if (n == 0) { log("  no MaxPayneCZ-*.exe in the zip"); return false; } return true;
    }
    boolean convertCz() {
        File cz = new File(loc, "cs-CZ"); File[] fs = cz.listFiles(); List<String> exes = new ArrayList<>(); if (fs != null) for (File f : fs) if (czExeEntry(f.getName())) exes.add(f.getPath());
        java.util.Collections.sort(exes); if (exes.isEmpty()) { log("  no Czech installer to convert"); return false; }
        StringBuilder src = new StringBuilder(); for (String e : exes) src.append(src.length() > 0 ? "|" : "").append(e);
        boolean gui = false, parts = true; for (String e : exes) if (e.toLowerCase(Locale.US).contains("gui")) gui = true; for (int k = 1; k <= 3; k++) { boolean has = false; for (String e : exes) if (e.toLowerCase(Locale.US).contains("part" + k)) has = true; if (!has) parts = false; }
        if (!gui) log("  WARNING: MaxPayneCZ-GUI.exe missing: no Czech texts, menu and HUD (only comics)"); if (!parts) log("  WARNING: not all of MaxPayneCZ-Part1..3.exe: some comics stay English");
        File baseRas = new File(root, "x_english.ras"), out = new File(root, RAS[7]);
        if (!baseRas.exists()) { log("  The game is not unpacked yet: the installers stay in " + cz.getPath() + " and the game converts them at its start (a few seconds, once)."); selectLanguage(7); return true; }
        if (!s_lib) { log("  The converter is missing here: the game converts the installers at its start."); selectLanguage(7); return true; }
        log("  converting " + exes.size() + " installer(s) for the game: texts, comics, HUD and fonts -> " + out.getPath() + " (voices stay English)");
        long t0 = System.currentTimeMillis();
        boolean ok = nativeConvert(src.toString(), baseRas.getPath(), "", out.getPath(), "", loc.getPath(), this);
        if (!ok) { log("  CONVERSION FAILED (see the lines above). The game stays in its language."); return false; }
        log(String.format(Locale.US, "  converted in %.1f s: %s (%s)", (System.currentTimeMillis() - t0) / 1000.0, out.getName(), mb(out.length())));
        for (String e : exes) new File(e).delete(); log("  the installers in " + cz.getPath() + " are deleted (the originals stay where they were)");
        log("  in the game: VR menu LANGUAGE > GAME LANGUAGE = CESTINA, or the house book SETTINGS > AUDIO > GAME LANGUAGE"); selectLanguage(7); return true;
    }
    boolean unzipCz(File zip) {   // MPVR_CZ_PACKS_DEV1450: unpack a Czech VR pack into localization/cs-CZ (only plain relative paths)
        File cz = new File(loc, "cs-CZ"); cz.mkdirs(); int n = 0; long bytes = 0;
        try (ZipFile z = new ZipFile(zip)) {
            String base = cz.getCanonicalPath() + File.separator;
            for (Enumeration<? extends ZipEntry> e = z.entries(); e.hasMoreElements(); ) { ZipEntry ze = e.nextElement(); if (ze.isDirectory()) continue;
                File out = new File(cz, ze.getName()); if (!out.getCanonicalPath().startsWith(base)) { log("  skipped (outside the folder): " + ze.getName()); continue; }
                out.getParentFile().mkdirs(); File part = new File(out.getPath() + ".part");
                try (InputStream in = z.getInputStream(ze); OutputStream o = new FileOutputStream(part)) { byte[] b = new byte[1 << 16]; int r; while ((r = in.read(b)) > 0) { o.write(b, 0, r); bytes += r; } }
                out.delete(); if (!part.renameTo(out)) { log("  UNPACK FAILED: " + ze.getName()); return false; } n++; }
        } catch (Exception ex) { log("  UNPACK FAILED: " + ex.getMessage()); return false; }
        log("  unpacked " + n + " files (" + mb(bytes) + ") into " + cz.getPath()); zip.delete();
        log("  in the game: VR menu LANGUAGE > SUBTITLE LANGUAGE = CESTINA, comics: LANGUAGE > COMIC CZ (after a restart)"); return true;
    }
    boolean copy(Item it, File dest) {
        File part = new File(dest.getPath() + ".part"); long total = it.size, n = 0, t0 = System.currentTimeMillis(), last = 0;
        log("  copying from " + (it.file != null ? it.file.getPath() : it.uri.toString()));
        log("            to " + dest.getPath() + "  (" + (total >= 0 ? mb(total) : "?") + ")");
        try (InputStream in = it.file != null ? new FileInputStream(it.file) : getContentResolver().openInputStream(it.uri); OutputStream out = new FileOutputStream(part)) {
            byte[] b = new byte[1 << 20]; int r;
            while ((r = in.read(b)) > 0) { out.write(b, 0, r); n += r; long now = System.currentTimeMillis();
                if (now - last > 250) { last = now; final long nn = n; final double sp = nn / 1048576.0 / Math.max(0.001, (now - t0) / 1000.0); final int pm = total > 0 ? (int) (nn * 1000 / total) : 0;
                    final String eta = total > 0 && sp > 0 ? String.format(Locale.US, ", %d s left", (long) ((total - nn) / 1048576.0 / sp)) : "";
                    ui.post(() -> { bar.setProgress(pm); prog.setText(String.format(Locale.US, "%s: %s of %s  (%.0f MB/s%s)", it.name, mb(nn), total > 0 ? mb(total) : "?", sp, eta)); }); } }
        } catch (Exception e) { log("  COPY FAILED: " + e.getMessage()); part.delete(); return false; }
        if (total > 0 && n != total) { log("  COPY FAILED: " + n + " of " + total + " bytes"); part.delete(); return false; }
        dest.delete(); if (!part.renameTo(dest)) { log("  COPY FAILED: cannot rename " + part.getName()); part.delete(); return false; }
        log(String.format(Locale.US, "  copied %s in %.1f s", mb(n), (System.currentTimeMillis() - t0) / 1000.0)); return true;
    }

    // ---------- starting the game ----------
    void startCountdown() {
        count = 5; stop.setVisibility(View.VISIBLE);
        countdown = new Runnable() { public void run() { if (countdown != this) return; if (count <= 0) { startGame(); return; } play.setText("PLAY (" + count + ")"); count--; ui.postDelayed(this, 1000); } };
        ui.post(countdown);
    }
    void cancelCountdown() { countdown = null; if (play != null) play.setText("PLAY"); if (stop != null) stop.setVisibility(View.GONE); }
    void startGame() {
        if (busy) return; cancelCountdown();
        if (restartGame) {   // the game may still be open with the old files (e.g. stuck on GAME FILES NOT FOUND): close it so it starts fresh
            ActivityManager am = (ActivityManager) getSystemService(ACTIVITY_SERVICE);
            if (am != null && am.getRunningAppProcesses() != null) for (ActivityManager.RunningAppProcessInfo p : am.getRunningAppProcesses())
                if (p.processName.equals(getPackageName()) && p.pid != android.os.Process.myPid()) { log("Closing the running game (pid " + p.pid + ") so it starts with the new files"); android.os.Process.killProcess(p.pid); }
        }
        log("Starting the game...");
        Intent i = new Intent(); i.setClassName(getPackageName(), "com.mpvr.MissionSandboxActivity"); i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        ui.postDelayed(() -> { startActivity(i); finish(); }, restartGame ? 600 : 0);
    }
}
