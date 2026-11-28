package com.sexecutor;

import android.app.Activity;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.PorterDuff;
import android.graphics.PorterDuffXfermode;
import android.graphics.Rect;
import android.graphics.RectF;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.os.Build;
import android.text.InputType;
import android.util.DisplayMetrics;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputMethodManager;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

import java.io.File;
import java.io.FileOutputStream;
import java.util.Arrays;
import java.util.Comparator;

/** S-Executor arayuzu: kayan S butonu + sagdan acilan panel. */
public final class UI {
    private static Activity act;
    private static FrameLayout root;
    private static ImageView fab;
    private static LinearLayout panel;
    private static FrameLayout content;
    private static LinearLayout iconBar;
    private static FrameLayout editorLayer;
    private static SharedPreferences prefs;

    private static float dp = 1f;
    private static int accent = 0xFF2F9BFF;
    private static int page = 0;
    private static boolean panelOpen = false;
    private static String tempCode = "";
    private static final boolean[] toggleState = new boolean[SMenu.TOGGLES.length];

    private static final int C_BG = 0xF0151827;
    private static final int C_CARD = 0xFF1F2235;
    private static final int C_TEXT = 0xFFEAEAF2;
    private static final int C_SUB = 0xFF9A9CB4;

    private static final int[] THEMES = {
        0xFF2F9BFF, 0xFF8E5CFF, 0xFF2ECC71, 0xFFFF5C5C, 0xFFFFB300, 0xFFFF6FB5, 0xFF00D2D3
    };

    // ------------------------------------------------------------ baslangic

    public static void start(final Activity a) {
        act = a;
        a.runOnUiThread(new Runnable() {
            @Override public void run() {
                try {
                    init();
                } catch (Throwable t) {
                    Native.log("UI init hatasi: " + t);
                }
            }
        });
    }

    private static void init() {
        if (root != null) return;
        dp = act.getResources().getDisplayMetrics().density;
        prefs = act.getSharedPreferences("sexecutor", Context.MODE_PRIVATE);
        accent = prefs.getInt("accent", accent);
        requestStorage();

        root = new FrameLayout(act);
        act.addContentView(root, new ViewGroup.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        buildFab();
        buildPanel();
        Native.log("arayuz hazir");
    }

    private static void requestStorage() {
        if (Build.VERSION.SDK_INT < 23) return;
        String w = "android.permission.WRITE_EXTERNAL_STORAGE";
        if (act.checkSelfPermission(w) != PackageManager.PERMISSION_GRANTED) {
            act.requestPermissions(new String[]{w, "android.permission.READ_EXTERNAL_STORAGE"}, 4242);
        }
    }

    // ------------------------------------------------------------ yuzen buton

    private static Bitmap roundedLogo(int size) {
        Bitmap src = Logo.bitmap();
        Bitmap out = Bitmap.createBitmap(size, size, Bitmap.Config.ARGB_8888);
        Canvas c = new Canvas(out);
        Paint p = new Paint(Paint.ANTI_ALIAS_FLAG | Paint.FILTER_BITMAP_FLAG);
        c.drawRoundRect(new RectF(0, 0, size, size), size * 0.30f, size * 0.30f, p);
        p.setXfermode(new PorterDuffXfermode(PorterDuff.Mode.SRC_IN));
        c.drawBitmap(src, null, new Rect(0, 0, size, size), p);
        return out;
    }

    private static void buildFab() {
        int size = (int) (50 * dp);
        fab = new ImageView(act);
        fab.setImageBitmap(roundedLogo(size));
        fab.setAlpha(0.92f);
        root.addView(fab, new FrameLayout.LayoutParams(size, size));
        fab.setX(8 * dp);
        fab.setY(act.getResources().getDisplayMetrics().heightPixels * 0.35f);
        fab.setOnTouchListener(new View.OnTouchListener() {
            float dx, dy, sx, sy;
            boolean moved;

            @Override public boolean onTouch(View v, MotionEvent e) {
                switch (e.getActionMasked()) {
                    case MotionEvent.ACTION_DOWN:
                        dx = v.getX() - e.getRawX();
                        dy = v.getY() - e.getRawY();
                        sx = e.getRawX();
                        sy = e.getRawY();
                        moved = false;
                        return true;
                    case MotionEvent.ACTION_MOVE:
                        if (Math.abs(e.getRawX() - sx) > 8 * dp || Math.abs(e.getRawY() - sy) > 8 * dp) {
                            moved = true;
                        }
                        if (moved) {
                            float nx = Math.max(0, Math.min(root.getWidth() - v.getWidth(), e.getRawX() + dx));
                            float ny = Math.max(0, Math.min(root.getHeight() - v.getHeight(), e.getRawY() + dy));
                            v.setX(nx);
                            v.setY(ny);
                        }
                        return true;
                    case MotionEvent.ACTION_UP:
                        if (!moved) togglePanel();
                        return true;
                    default:
                        return false;
                }
            }
        });
    }

    // ------------------------------------------------------------ panel

    private static void buildPanel() {
        DisplayMetrics dm = act.getResources().getDisplayMetrics();
        int pw = (int) Math.min(dm.widthPixels * 0.62f, 660 * dp);
        FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(
                pw, ViewGroup.LayoutParams.MATCH_PARENT, Gravity.END);
        lp.setMargins(0, (int) (6 * dp), (int) (6 * dp), (int) (6 * dp));

        panel = new LinearLayout(act);
        panel.setOrientation(LinearLayout.HORIZONTAL);
        panel.setBackground(round(C_BG, 22, 0x33FFFFFF));
        panel.setClickable(true);
        panel.setVisibility(View.GONE);
        root.addView(panel, lp);

        content = new FrameLayout(act);
        panel.addView(content, new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.MATCH_PARENT, 1f));

        iconBar = new LinearLayout(act);
        iconBar.setOrientation(LinearLayout.VERTICAL);
        iconBar.setGravity(Gravity.CENTER_HORIZONTAL);
        int ip = (int) (8 * dp);
        iconBar.setPadding(ip, ip, ip, ip);
        panel.addView(iconBar, new LinearLayout.LayoutParams((int) (66 * dp), ViewGroup.LayoutParams.MATCH_PARENT));

        showPage(page);
    }

    private static void rebuildPanel() {
        boolean open = panelOpen;
        root.removeView(panel);
        buildPanel();
        if (open) {
            panel.setVisibility(View.VISIBLE);
            panel.setTranslationX(0);
        }
    }

    private static int panelWidth() {
        return panel.getLayoutParams().width;
    }

    private static void togglePanel() {
        if (panelOpen) hidePanel(); else showPanel();
    }

    private static void showPanel() {
        panelOpen = true;
        showPage(page);
        panel.setVisibility(View.VISIBLE);
        panel.setTranslationX(panelWidth());
        panel.animate().translationX(0).setDuration(180).start();
    }

    private static void hidePanel() {
        panelOpen = false;
        panel.animate().translationX(panelWidth()).setDuration(160).withEndAction(new Runnable() {
            @Override public void run() {
                if (!panelOpen) panel.setVisibility(View.GONE);
            }
        }).start();
    }

    private static void buildIconBar() {
        iconBar.removeAllViews();
        String[] glyph = {"\u2302", "\uD83C\uDFAE", "S", "\u2699", "\u2715"};
        for (int i = 0; i < 5; i++) {
            final int idx = i;
            if (i == 4) {
                iconBar.addView(new View(act), new LinearLayout.LayoutParams(1, 0, 1f));
            }
            TextView b = new TextView(act);
            b.setText(glyph[i]);
            b.setGravity(Gravity.CENTER);
            b.setTextSize(TypedValue.COMPLEX_UNIT_SP, 22);
            b.setTypeface(Typeface.DEFAULT_BOLD);
            boolean active = (i == page) && i != 4 && i != 1;
            b.setTextColor(active ? Color.WHITE : C_SUB);
            b.setBackground(round(active ? accent : C_CARD, 14, 0));
            LinearLayout.LayoutParams p = new LinearLayout.LayoutParams((int) (50 * dp), (int) (50 * dp));
            p.topMargin = (int) (8 * dp);
            iconBar.addView(b, p);
            b.setOnClickListener(new View.OnClickListener() {
                @Override public void onClick(View v) {
                    if (idx == 4) hidePanel();
                    else if (idx == 1) openEditor(false);
                    else showPage(idx);
                }
            });
        }
    }

    private static void showPage(int i) {
        page = i;
        content.removeAllViews();
        View v;
        switch (i) {
            case 2: v = pageSMenu(); break;
            case 3: v = pageSettings(); break;
            default: v = pageHome(); page = 0; break;
        }
        content.addView(v, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        buildIconBar();
    }

    // ------------------------------------------------------------ sayfalar

    private static File scriptsDir() {
        String b = Native.baseDir();
        if (b == null || b.length() == 0) b = "/sdcard/S-Executor";
        File d = new File(b, "scripts");
        d.mkdirs();
        return d;
    }

    private static View pageHome() {
        LinearLayout col = column();
        col.addView(text("Ana Sayfa", 20, C_TEXT, true));
        col.addView(text("Scriptler: " + scriptsDir().getAbsolutePath(), 11, C_SUB, false));

        LinearLayout row = new LinearLayout(act);
        row.setOrientation(LinearLayout.HORIZONTAL);
        row.addView(button("+ Script ekle", true, new View.OnClickListener() {
            @Override public void onClick(View v) { openEditor(true); }
        }), margins(0, 10, 8, 0));
        row.addView(button("Yenile", false, new View.OnClickListener() {
            @Override public void onClick(View v) { showPage(0); }
        }), margins(0, 10, 0, 0));
        col.addView(row);

        File[] files = scriptsDir().listFiles();
        if (files != null) {
            Arrays.sort(files, new Comparator<File>() {
                @Override public int compare(File a, File b) { return a.getName().compareToIgnoreCase(b.getName()); }
            });
        }

        ScrollView sv = new ScrollView(act);
        LinearLayout list = new LinearLayout(act);
        list.setOrientation(LinearLayout.VERTICAL);
        sv.addView(list);
        int count = 0;
        if (files != null) {
            for (final File f : files) {
                if (!f.isFile() || !f.getName().toLowerCase().endsWith(".lua")) continue;
                count++;
                LinearLayout card = card();
                String nm = f.getName().substring(0, f.getName().length() - 4);
                card.addView(text(nm, 15, C_TEXT, true), new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
                TextView run = button("\u25B6 Çalıştır", true, new View.OnClickListener() {
                    @Override public void onClick(View v) {
                        Native.runFile(f.getAbsolutePath());
                        toast("Çalıştırıldı: " + f.getName());
                    }
                });
                run.setOnLongClickListener(new View.OnLongClickListener() {
                    @Override public boolean onLongClick(View v) { return false; }
                });
                card.addView(run);
                TextView del = button("Sil", false, new View.OnClickListener() {
                    @Override public void onClick(View v) { toast("Silmek için basılı tut"); }
                });
                del.setOnLongClickListener(new View.OnLongClickListener() {
                    @Override public boolean onLongClick(View v) {
                        f.delete();
                        showPage(0);
                        return true;
                    }
                });
                card.addView(del, margins(0, 0, 0, 0));
                list.addView(card, cardParams());
            }
        }
        if (count == 0) {
            TextView t = text("Henüz script yok. '+ Script ekle' ile yapıştır ya da .lua dosyasını bu klasöre at. "
                    + "Klasör görünmüyorsa depolama iznini kontrol et.", 13, C_SUB, false);
            t.setPadding(0, (int) (14 * dp), 0, 0);
            list.addView(t);
        }
        col.addView(sv, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));
        return col;
    }

    private static View pageSMenu() {
        LinearLayout col = column();
        col.addView(text("S-Menu", 20, C_TEXT, true));
        col.addView(text("Hazır Lua scriptleri", 12, C_SUB, false));

        ScrollView sv = new ScrollView(act);
        LinearLayout list = new LinearLayout(act);
        list.setOrientation(LinearLayout.VERTICAL);
        sv.addView(list);

        for (int i = 0; i < SMenu.TOGGLES.length; i++) {
            final int idx = i;
            final String[] t = SMenu.TOGGLES[i];
            LinearLayout card = card();
            card.addView(titleDesc(t[0], t[1]), new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
            final TextView sw = button(toggleState[i] ? "AÇIK" : "KAPALI", toggleState[i], null);
            sw.setOnClickListener(new View.OnClickListener() {
                @Override public void onClick(View v) {
                    toggleState[idx] = !toggleState[idx];
                    Native.run("S-Menu: " + t[0], toggleState[idx] ? t[2] : t[3]);
                    showPage(2);
                }
            });
            card.addView(sw);
            list.addView(card, cardParams());
        }

        for (final String[] it : SMenu.ITEMS) {
            LinearLayout card = card();
            card.addView(titleDesc(it[0], it[1]), new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
            card.addView(button("Çalıştır", true, new View.OnClickListener() {
                @Override public void onClick(View v) {
                    Native.run("S-Menu: " + it[0], it[2]);
                    toast(it[0]);
                }
            }));
            list.addView(card, cardParams());
        }
        col.addView(sv, new LinearLayout.LayoutParams(ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f));
        return col;
    }

    private static View pageSettings() {
        LinearLayout col = column();
        col.addView(text("Ayarlar", 20, C_TEXT, true));

        TextView th = text("Tema rengi", 14, C_TEXT, true);
        th.setPadding(0, (int) (12 * dp), 0, (int) (6 * dp));
        col.addView(th);

        LinearLayout sw = new LinearLayout(act);
        sw.setOrientation(LinearLayout.HORIZONTAL);
        for (final int c : THEMES) {
            View dot = new View(act);
            GradientDrawable g = new GradientDrawable();
            g.setShape(GradientDrawable.OVAL);
            g.setColor(c);
            if (c == accent) g.setStroke((int) (3 * dp), Color.WHITE);
            dot.setBackground(g);
            dot.setOnClickListener(new View.OnClickListener() {
                @Override public void onClick(View v) {
                    accent = c;
                    prefs.edit().putInt("accent", c).apply();
                    rebuildPanel();
                }
            });
            LinearLayout.LayoutParams p = new LinearLayout.LayoutParams((int) (36 * dp), (int) (36 * dp));
            p.rightMargin = (int) (10 * dp);
            sw.addView(dot, p);
        }
        col.addView(sw);

        LinearLayout c1 = card();
        c1.addView(titleDesc("Ekran kaydı", "Oyunu panel içinden kaydet"), new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        c1.addView(text("Yakında", 12, C_SUB, true));
        col.addView(c1, cardParams());

        LinearLayout c2 = card();
        c2.addView(titleDesc("Araç seçme menüsü", "Gelişmiş ve modern 3D arayüz"), new LinearLayout.LayoutParams(0, ViewGroup.LayoutParams.WRAP_CONTENT, 1f));
        c2.addView(text("Yakında", 12, C_SUB, true));
        col.addView(c2, cardParams());

        boolean ok = scriptsDir().canWrite();
        TextView info = text("S-Executor 0.2  \u2022  Lua 5.4\nDepolama: " + (ok ? "yazılabilir" : "İZİN GEREKLİ (uygulama izinlerinden depolamayı aç)"),
                12, ok ? C_SUB : 0xFFFF8A80, false);
        info.setPadding(0, (int) (14 * dp), 0, 0);
        col.addView(info);
        return col;
    }

    // ------------------------------------------------------------ editor katmani

    private static void openEditor(final boolean saveMode) {
        if (editorLayer != null) return;
        editorLayer = new FrameLayout(act);
        editorLayer.setBackgroundColor(0xDD0B0D18);
        editorLayer.setClickable(true);

        LinearLayout box = new LinearLayout(act);
        box.setOrientation(LinearLayout.VERTICAL);
        int pad = (int) (14 * dp);
        box.setPadding(pad, pad, pad, pad);
        editorLayer.addView(box, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));

        box.addView(text(saveMode ? "Yeni script" : "Script editörü (geçici, kaydedilmez)", 18, C_TEXT, true));

        final EditText nameEt = saveMode ? edit("Script adı (örn. para)", false) : null;
        final EditText codeEt = edit("-- Lua kodunu buraya yapıştır", true);
        if (!saveMode) codeEt.setText(tempCode);

        LinearLayout row = new LinearLayout(act);
        row.setOrientation(LinearLayout.HORIZONTAL);

        if (saveMode) {
            row.addView(button("Kaydet", true, new View.OnClickListener() {
                @Override public void onClick(View v) { saveScript(nameEt, codeEt, false); }
            }), margins(0, 8, 8, 0));
            row.addView(button("Kaydet ve çalıştır", true, new View.OnClickListener() {
                @Override public void onClick(View v) { saveScript(nameEt, codeEt, true); }
            }), margins(0, 8, 8, 0));
            row.addView(button("Panodan yapıştır", false, new View.OnClickListener() {
                @Override public void onClick(View v) { codeEt.setText(clipText()); }
            }), margins(0, 8, 8, 0));
        } else {
            row.addView(button("Çalıştır", true, new View.OnClickListener() {
                @Override public void onClick(View v) { runCode(codeEt.getText().toString()); }
            }), margins(0, 8, 8, 0));
            row.addView(button("Panodan çalıştır", true, new View.OnClickListener() {
                @Override public void onClick(View v) { runCode(clipText()); }
            }), margins(0, 8, 8, 0));
            row.addView(button("Panodan yapıştır", false, new View.OnClickListener() {
                @Override public void onClick(View v) { codeEt.setText(clipText()); }
            }), margins(0, 8, 8, 0));
            row.addView(button("Temizle", false, new View.OnClickListener() {
                @Override public void onClick(View v) { codeEt.setText(""); }
            }), margins(0, 8, 8, 0));
        }
        row.addView(button("Kapat", false, new View.OnClickListener() {
            @Override public void onClick(View v) {
                if (!saveMode) tempCode = codeEt.getText().toString();
                closeEditor();
            }
        }), margins(0, 8, 0, 0));

        // butonlar ustte: klavye acilinca kapanmasin
        HorizontalScrollerFix.add(box, row);
        if (nameEt != null) box.addView(nameEt, margins(0, 10, 0, 0));
        box.addView(codeEt, marginsFill(10));

        root.addView(editorLayer, new FrameLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
    }

    private static void closeEditor() {
        if (editorLayer == null) return;
        try {
            InputMethodManager imm = (InputMethodManager) act.getSystemService(Context.INPUT_METHOD_SERVICE);
            if (imm != null) imm.hideSoftInputFromWindow(editorLayer.getWindowToken(), 0);
        } catch (Throwable ignored) { }
        root.removeView(editorLayer);
        editorLayer = null;
        if (page == 0 && panelOpen) showPage(0);
    }

    private static void runCode(String code) {
        if (code == null || code.trim().length() == 0) {
            toast("Kod boş");
            return;
        }
        Native.run("editor", code);
        toast("Çalıştırıldı");
    }

    private static void saveScript(EditText nameEt, EditText codeEt, boolean alsoRun) {
        String name = nameEt.getText().toString().trim().replaceAll("[^A-Za-z0-9_\\-. ]", "_");
        if (name.endsWith(".lua")) name = name.substring(0, name.length() - 4);
        String code = codeEt.getText().toString();
        if (name.length() == 0) { toast("Script adı gerekli"); return; }
        if (code.trim().length() == 0) { toast("Kod boş"); return; }
        File f = new File(scriptsDir(), name + ".lua");
        try {
            FileOutputStream out = new FileOutputStream(f);
            out.write(code.getBytes("UTF-8"));
            out.close();
        } catch (Exception e) {
            toast("Kaydedilemedi (depolama izni?): " + e.getMessage());
            return;
        }
        toast("Kaydedildi: " + f.getName());
        if (alsoRun) Native.run(name, code);
        closeEditor();
    }

    // ------------------------------------------------------------ yardimcilar

    private static String clipText() {
        ClipboardManager cm = (ClipboardManager) act.getSystemService(Context.CLIPBOARD_SERVICE);
        if (cm == null || !cm.hasPrimaryClip()) return "";
        ClipData d = cm.getPrimaryClip();
        if (d == null || d.getItemCount() == 0) return "";
        CharSequence s = d.getItemAt(0).coerceToText(act);
        return s == null ? "" : s.toString();
    }

    private static void toast(String s) {
        Toast.makeText(act, s, Toast.LENGTH_SHORT).show();
    }

    private static GradientDrawable round(int color, float rDp, int stroke) {
        GradientDrawable g = new GradientDrawable();
        g.setColor(color);
        g.setCornerRadius(rDp * dp);
        if (stroke != 0) g.setStroke((int) Math.max(1, dp), stroke);
        return g;
    }

    private static LinearLayout column() {
        LinearLayout c = new LinearLayout(act);
        c.setOrientation(LinearLayout.VERTICAL);
        int p = (int) (14 * dp);
        c.setPadding(p, p, p, p);
        return c;
    }

    private static TextView text(String s, int sp, int color, boolean bold) {
        TextView t = new TextView(act);
        t.setText(s);
        t.setTextSize(TypedValue.COMPLEX_UNIT_SP, sp);
        t.setTextColor(color);
        if (bold) t.setTypeface(Typeface.DEFAULT_BOLD);
        return t;
    }

    private static TextView button(String label, boolean filled, View.OnClickListener l) {
        TextView b = text(label, 14, filled ? Color.WHITE : C_TEXT, true);
        b.setGravity(Gravity.CENTER);
        int ph = (int) (14 * dp);
        int pv = (int) (9 * dp);
        b.setPadding(ph, pv, ph, pv);
        b.setBackground(round(filled ? accent : C_CARD, 12, filled ? 0 : 0x33FFFFFF));
        if (l != null) b.setOnClickListener(l);
        return b;
    }

    private static LinearLayout card() {
        LinearLayout c = new LinearLayout(act);
        c.setOrientation(LinearLayout.HORIZONTAL);
        c.setGravity(Gravity.CENTER_VERTICAL);
        int p = (int) (12 * dp);
        c.setPadding(p, p, p, p);
        c.setBackground(round(C_CARD, 14, 0));
        return c;
    }

    private static LinearLayout.LayoutParams cardParams() {
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        p.topMargin = (int) (8 * dp);
        return p;
    }

    private static LinearLayout titleDesc(String title, String desc) {
        LinearLayout c = new LinearLayout(act);
        c.setOrientation(LinearLayout.VERTICAL);
        c.addView(text(title, 15, C_TEXT, true));
        if (desc != null && desc.length() > 0) c.addView(text(desc, 11, C_SUB, false));
        return c;
    }

    private static LinearLayout.LayoutParams margins(int l, int t, int r, int b) {
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.WRAP_CONTENT, ViewGroup.LayoutParams.WRAP_CONTENT);
        p.setMargins((int) (l * dp), (int) (t * dp), (int) (r * dp), (int) (b * dp));
        return p;
    }

    private static LinearLayout.LayoutParams marginsFill(int top) {
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(
                ViewGroup.LayoutParams.MATCH_PARENT, 0, 1f);
        p.topMargin = (int) (top * dp);
        return p;
    }

    private static EditText edit(String hint, boolean multi) {
        EditText e = new EditText(act);
        e.setHint(hint);
        e.setHintTextColor(C_SUB);
        e.setTextColor(C_TEXT);
        e.setTypeface(Typeface.MONOSPACE);
        e.setTextSize(TypedValue.COMPLEX_UNIT_SP, 14);
        e.setBackground(round(C_CARD, 12, 0x22FFFFFF));
        int p = (int) (10 * dp);
        e.setPadding(p, p, p, p);
        e.setImeOptions(EditorInfo.IME_FLAG_NO_EXTRACT_UI | EditorInfo.IME_FLAG_NO_FULLSCREEN);
        if (multi) {
            e.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_MULTI_LINE
                    | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);
            e.setGravity(Gravity.TOP | Gravity.START);
        } else {
            e.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);
            e.setSingleLine(true);
        }
        return e;
    }

    /** Buton satirini sigmazsa yatay kaydirilabilir hale getirir. */
    private static final class HorizontalScrollerFix {
        static void add(LinearLayout box, LinearLayout row) {
            android.widget.HorizontalScrollView hs = new android.widget.HorizontalScrollView(act);
            hs.setHorizontalScrollBarEnabled(false);
            hs.addView(row);
            box.addView(hs, margins(0, 0, 0, 0));
        }
    }
}
