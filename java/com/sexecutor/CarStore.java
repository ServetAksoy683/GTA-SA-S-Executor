package com.sexecutor;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.FileReader;
import java.io.IOException;
import java.io.OutputStream;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Comparator;
import java.util.HashMap;
import java.util.Map;
import java.util.zip.ZipEntry;
import java.util.zip.ZipInputStream;

/** Iceri aktarilan arabalar: cars/<klasor>/ icinde .dff/.txd ve meta.txt. */
final class CarStore {

    static final class Car {
        File dir;
        String base;       // dff dosya adi (uzantisiz)
        String display;    // listede gorunen ad
        File dff;
        File txd;          // yoksa null
        int model;         // 400..611, bilinmiyorsa -1
        boolean tex;       // TXD (doku) da uygulansin mi; varsayilan kapali
        boolean active;
    }

    static File root() {
        String b = Native.baseDir();
        if (b == null || b.length() == 0) b = "/sdcard/S-Executor";
        File d = new File(b, "cars");
        d.mkdirs();
        return d;
    }

    // ------------------------------------------------------------ listeleme

    static ArrayList<Car> list() {
        ArrayList<Car> out = new ArrayList<Car>();
        HashMap<Integer, String> active = new HashMap<Integer, String>();
        String act = Native.carList();
        if (act != null) {
            for (String line : act.split("\n")) {
                String[] p = line.split("\\|", -1);
                if (p.length >= 2) {
                    try { active.put(Integer.parseInt(p[0]), p[1]); } catch (Exception ignored) { }
                }
            }
        }
        File[] dirs = root().listFiles();
        if (dirs == null) return out;
        Arrays.sort(dirs, new Comparator<File>() {
            @Override public int compare(File a, File b) { return a.getName().compareToIgnoreCase(b.getName()); }
        });
        for (File dir : dirs) {
            if (!dir.isDirectory()) continue;
            File[] fs = dir.listFiles();
            if (fs == null) continue;
            Map<String, int[]> meta = readMeta(dir);
            ArrayList<Car> inDir = new ArrayList<Car>();
            for (File f : fs) {
                String n = f.getName();
                if (!n.toLowerCase().endsWith(".dff")) continue;
                Car c = new Car();
                c.dir = dir;
                c.dff = f;
                c.base = n.substring(0, n.length() - 4);
                for (File t : fs) {
                    if (t.getName().equalsIgnoreCase(c.base + ".txd")) c.txd = t;
                }
                int[] m = meta.get(c.base);
                c.model = (m != null && m[0] >= 400) ? m[0] : Vehicles.idOf(c.base);
                c.tex = m != null && m[1] == 1;
                String path = active.get(c.model);
                c.active = path != null && path.equals(f.getAbsolutePath());
                inDir.add(c);
            }
            for (Car c : inDir) {
                c.display = pretty(dir.getName()) + (inDir.size() > 1 ? " - " + c.base : "");
                out.add(c);
            }
        }
        return out;
    }

    private static Map<String, int[]> readMeta(File dir) {
        HashMap<String, int[]> m = new HashMap<String, int[]>();
        File f = new File(dir, "meta.txt");
        if (!f.exists()) return m;
        BufferedReader r = null;
        try {
            r = new BufferedReader(new FileReader(f));
            String line;
            while ((line = r.readLine()) != null) {
                String[] p = line.split("\\|");
                if (p.length >= 2) {
                    int tex = p.length >= 3 ? Integer.parseInt(p[2].trim()) : 0;
                    m.put(p[0], new int[]{Integer.parseInt(p[1].trim()), tex});
                }
            }
        } catch (Exception ignored) {
        } finally {
            try { if (r != null) r.close(); } catch (IOException ignored) { }
        }
        return m;
    }

    private static void writeMeta(File dir, Map<String, int[]> meta) {
        try {
            FileOutputStream out = new FileOutputStream(new File(dir, "meta.txt"));
            StringBuilder sb = new StringBuilder();
            for (Map.Entry<String, int[]> e : meta.entrySet()) {
                sb.append(e.getKey()).append('|').append(e.getValue()[0]).append('|').append(e.getValue()[1]).append('\n');
            }
            out.write(sb.toString().getBytes("UTF-8"));
            out.close();
        } catch (Exception ignored) { }
    }

    static String pretty(String folder) {
        String s = folder.replace('-', ' ').replace('_', ' ').trim();
        StringBuilder sb = new StringBuilder();
        boolean up = true;
        for (int i = 0; i < s.length(); i++) {
            char ch = s.charAt(i);
            sb.append(up ? Character.toUpperCase(ch) : ch);
            up = ch == ' ';
        }
        return sb.toString();
    }

    // ------------------------------------------------------------ iceri aktarma

    /** Zip icindeki .dff ve .txd dosyalarini cars/<ad>/ altina cikarir. Mesaj dondurur. */
    static String importZip(File zip) throws IOException {
        String name = zip.getName();
        if (name.toLowerCase().endsWith(".zip")) name = name.substring(0, name.length() - 4);
        name = name.replaceAll("(_\\d+)+$", "").replaceAll("[^A-Za-z0-9._ -]", "_");
        if (name.length() == 0) name = "arac";
        File dir = new File(root(), name);
        dir.mkdirs();

        int dffs = 0, txds = 0;
        ZipInputStream zis = new ZipInputStream(new FileInputStream(zip));
        try {
            ZipEntry e;
            byte[] buf = new byte[64 * 1024];
            while ((e = zis.getNextEntry()) != null) {
                if (e.isDirectory()) continue;
                String entry = e.getName();
                String leaf = entry.substring(entry.lastIndexOf('/') + 1);
                String low = leaf.toLowerCase();
                boolean isDff = low.endsWith(".dff");
                boolean isTxd = low.endsWith(".txd");
                if (!isDff && !isTxd) continue;
                if (leaf.length() == 0 || leaf.startsWith(".")) continue;
                OutputStream out = new FileOutputStream(new File(dir, leaf));
                try {
                    int n;
                    while ((n = zis.read(buf)) > 0) out.write(buf, 0, n);
                } finally {
                    out.close();
                }
                if (isDff) dffs++; else txds++;
            }
        } finally {
            zis.close();
        }
        if (dffs == 0) {
            deleteRec(dir);
            throw new IOException("Zip içinde .dff bulunamadı");
        }
        return pretty(name) + ": " + dffs + " model, " + txds + " doku aktarıldı";
    }

    // ------------------------------------------------------------ islemler

    static void setActive(Car c, boolean on) {
        if (on) {
            if (c.model < 400 || c.model > 611) return;
            String txd = (c.tex && c.txd != null) ? c.txd.getAbsolutePath() : "";
            Native.carSet(c.model, c.dff.getAbsolutePath(), txd);
        } else if (c.model >= 400) {
            Native.carClear(c.model);
        }
    }

    private static void saveCarMeta(Car c) {
        Map<String, int[]> meta = readMeta(c.dir);
        meta.put(c.base, new int[]{c.model, c.tex ? 1 : 0});
        writeMeta(c.dir, meta);
    }

    static void setModel(Car c, int model) {
        boolean wasActive = c.active;
        if (wasActive) setActive(c, false);
        c.model = model;
        saveCarMeta(c);
        if (wasActive) setActive(c, true);
    }

    static void setTex(Car c, boolean tex) {
        c.tex = tex;
        saveCarMeta(c);
        if (c.active) setActive(c, true);
    }

    static void delete(Car c) {
        if (c.active) setActive(c, false);
        c.dff.delete();
        if (c.txd != null) c.txd.delete();
        File[] left = c.dir.listFiles();
        boolean anyDff = false;
        if (left != null) for (File f : left) if (f.getName().toLowerCase().endsWith(".dff")) anyDff = true;
        if (!anyDff) deleteRec(c.dir);
    }

    private static void deleteRec(File f) {
        File[] fs = f.listFiles();
        if (fs != null) for (File x : fs) deleteRec(x);
        f.delete();
    }

    static String sizeOf(File f) {
        if (f == null) return "yok";
        long n = f.length();
        if (n >= 1024 * 1024) return String.format("%.1f MB", n / 1048576.0);
        return (n / 1024) + " KB";
    }

}
