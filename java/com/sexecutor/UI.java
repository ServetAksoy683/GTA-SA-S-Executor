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
import android.graphics.drawable.GradientDrawable;
import android.os.Build;
import android.os.Handler;
import android.os.Looper;
import android.text.Editable;
import android.text.TextUtils;
import android.text.TextWatcher;
import android.util.DisplayMetrics;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.ViewTreeObserver;
import android.view.inputmethod.InputMethodManager;
import android.widget.EditText;
import android.widget.FrameLayout;
import android.widget.HorizontalScrollView;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.io.File;
import java.io.FileOutputStream;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.Comparator;

/** S-Executor arayuzu: kayan S butonu + sagdan acilan Delta tarzi panel. */
public final class UI {
    private static final int MATCH = Kit.MATCH;
    private static final int WRAP = Kit.WRAP;

    private static Activity act;
    private static FrameLayout root;
    private static FrameLayout winLayer;
    private static ImageView fab;
    private static LinearLayout panel;
    private static FrameLayout content;
    private static LinearLayout iconBar;
    private static SharedPreferences prefs;
    private static final Handler H = new Handler(Looper.getMainLooper());

    private static int page = 0;
    private static boolean panelOpen = false;
    private static String homeFilter = "";
    private static final boolean[] toggleState = new boolean[SMenu.TOGGLES.length];

    // editor sekmeleri (bellekte; oyundan cikinca silinir)
    private static final class Tab {
        String name;
        String code;
        Tab(String n, String c) { name = n; code = c; }
    }
    private static final ArrayList<Tab> tabs = new ArrayList<Tab>();
    private static int tabCur = 0;
    private static int nextTab = 2;
    private static EditText edEt;
    private static boolean edLoading = false;
    private static LinearLayout tabBar;
    private static TextView stFps;
    private static TextView stTasks;
    private static TextView consoleTv;
    private static ScrollView consoleSv;
    private static String lastLog = "";

    private static final int[] THEMES = {
        0xFF2B9BFF, 0xFF8E5CFF, 0xFF2ECC71, 0xFFFF5C5C, 0xFFFFB300, 0xFFFF6FB5, 0xFF00D2D3
    };

    private static final String DEFAULT_CODE =
            "-- S-Executor'ı kullandığın için teşekkürler <3\n"
            + "-- Kişisel kullanım için yapıldı. Lua 5.4\n"
            + "-- Soldaki S-Mod kartına basarak hazır arayüzü açabilirsin.\n\n"
            + "print(\"Merhaba S-Executor\")\n";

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
        Kit.act = act;
        Kit.dp = act.getResources().getDisplayMetrics().density;
        prefs = act.getSharedPreferences("sexecutor", Context.MODE_PRIVATE);
        Kit.accent = prefs.getInt("accent", Kit.accent);
        try {
            java.io.File ext = act.getExternalFilesDir(null);
            if (ext != null) {
                new java.io.File(ext, "texdb").mkdirs();
                new java.io.File(ext, "mods").mkdirs();
            }
        } catch (Throwable ignored) { }
        tabs.add(new Tab("script1.lua", DEFAULT_CODE));
        root = new FrameLayout(act);
        act.addContentView(root, new ViewGroup.LayoutParams(MATCH, MATCH));
        buildPanel();
        winLayer = new FrameLayout(act);
        root.addView(winLayer, new FrameLayout.LayoutParams(MATCH, MATCH));
        LuaUi.init(winLayer);
        buildFab();
        installKeyboardLift();
        H.post(LOOP);
        Native.log("arayuz hazir");
    }

    /** Klavye acilinca arayuz yukari kalksin. */
    private static void installKeyboardLift() {
        root.getViewTreeObserver().addOnGlobalLayoutListener(new ViewTreeObserver.OnGlobalLayoutListener() {
            @Override public void onGlobalLayout() {
                Rect r = new Rect();
                root.getWindowVisibleDisplayFrame(r);
                int full = root.getRootView().getHeight();
                int hidden = full - r.bottom;
                int pad = hidden > Kit.px(120) ? hidden : 0;
                if (root.getPaddingBottom() != pad) root.setPadding(0, 0, 0, pad);
            }
        });
    }

    private static final Runnable LOOP = new Runnable() {
        int n = 0;
        @Override public void run() {
            try {
                String f = Native.pollUi();
                if (f != null) LuaUi.applyFrame(f);
                if ((++n % 20) == 0) slowTick();
            } catch (Throwable t) {
                Native.log("dongu hatasi: " + t);
            }
            H.postDelayed(this, 33);
        }
    };

    private static void slowTick() {
        String[] s = Native.stats().split("\\|");
        if (!panelOpen) return;
        if (page == 1 && stFps != null && s.length >= 2) {
            stFps.setText(s[0] + " FPS");
            stTasks.setText(s[1] + " görev");
        }
        if (page == 4 && consoleTv != null) {
            String log = Native.getLog();
            if (!log.equals(lastLog)) {
                lastLog = log;
                consoleTv.setText(log);
                consoleSv.post(new Runnable() {
                    @Override public void run() { consoleSv.fullScroll(View.FOCUS_DOWN); }
                });
            }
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
        int size = Kit.px(50);
        fab = new ImageView(act);
        fab.setImageBitmap(roundedLogo(size));
        fab.setAlpha(0.92f);
        root.addView(fab, new FrameLayout.LayoutParams(size, size));
        fab.setX(Kit.px(8));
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
                        if (Math.abs(e.getRawX() - sx) > Kit.px(8) || Math.abs(e.getRawY() - sy) > Kit.px(8)) {
                            moved = true;
                        }
                        if (moved) {
                            v.setX(Math.max(0, Math.min(root.getWidth() - v.getWidth(), e.getRawX() + dx)));
                            v.setY(Math.max(0, Math.min(root.getHeight() - v.getHeight(), e.getRawY() + dy)));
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

    private static int panelWidth() {
        DisplayMetrics dm = act.getResources().getDisplayMetrics();
        return (int) Math.min(dm.widthPixels * 0.80f, Kit.px(1000));
    }

    private static void buildPanel() {
        FrameLayout.LayoutParams lp = new FrameLayout.LayoutParams(panelWidth(), MATCH, Gravity.END);
        panel = new LinearLayout(act);
        panel.setOrientation(LinearLayout.HORIZONTAL);
        panel.setClickable(true);
        panel.setVisibility(View.GONE);
        root.addView(panel, 0, lp);

        content = new FrameLayout(act);
        content.setBackgroundColor(0x4D090B14);
        panel.addView(content, new LinearLayout.LayoutParams(0, MATCH, 1f));

        iconBar = new LinearLayout(act);
        iconBar.setOrientation(LinearLayout.VERTICAL);
        iconBar.setGravity(Gravity.CENTER_HORIZONTAL);
        iconBar.setPadding(Kit.px(8), Kit.px(14), Kit.px(8), Kit.px(14));
        iconBar.setBackgroundColor(Kit.BAR);
        panel.addView(iconBar, new LinearLayout.LayoutParams(Kit.px(76), MATCH));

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
        hideIme();
        panel.animate().translationX(panelWidth()).setDuration(160).withEndAction(new Runnable() {
            @Override public void run() {
                if (!panelOpen) panel.setVisibility(View.GONE);
            }
        }).start();
    }

    private static void hideIme() {
        try {
            InputMethodManager imm = (InputMethodManager) act.getSystemService(Context.INPUT_METHOD_SERVICE);
            if (imm != null && root != null) imm.hideSoftInputFromWindow(root.getWindowToken(), 0);
        } catch (Throwable ignored) { }
    }

    private static void buildIconBar() {
        iconBar.removeAllViews();
        int[] icons = {Icons.HOME, Icons.GAMEPAD, Icons.BOLT, Icons.CAR, Icons.TERMINAL, Icons.GEAR, Icons.EXIT};
        for (int i = 0; i < icons.length; i++) {
            final int idx = i;
            if (i == icons.length - 1) {
                iconBar.addView(new View(act), new LinearLayout.LayoutParams(1, 0, 1f));
            }
            boolean active = (i == page) && i != icons.length - 1;
            int bg = active ? Kit.accent : 0xFF2A2D3E;
            FrameLayout chip = new FrameLayout(act);
            chip.setBackground(Kit.round(bg, 15, 0, 0));
            Icons.IconView ic = new Icons.IconView(act, icons[i], active ? Color.WHITE : 0xFFB5B9CF, bg);
            int pad = Kit.px(13);
            ic.setPadding(pad, pad, pad, pad);
            chip.addView(ic, new FrameLayout.LayoutParams(MATCH, MATCH));
            chip.setOnClickListener(new View.OnClickListener() {
                @Override public void onClick(View v) {
                    if (idx == 6) hidePanel(); else showPage(idx);
                }
            });
            iconBar.addView(chip, Kit.lpm(Kit.px(52), Kit.px(52), 0f, 0, 8, 0, 0));
        }
    }

    private static void showPage(int i) {
        page = i;
        content.removeAllViews();
        edEt = null;
        stFps = null;
        consoleTv = null;
        View v;
        switch (i) {
            case 1: v = pageEditor(); break;
            case 2: v = pageSMenu(); break;
            case 3: v = pageCars(); break;
            case 4: v = pageConsole(); break;
            case 5: v = pageSettings(); break;
            default: v = pageHome(); page = 0; break;
        }
        content.addView(v, new FrameLayout.LayoutParams(MATCH, MATCH));
        buildIconBar();
    }

    // ------------------------------------------------------------ ortak parcalar

    private static LinearLayout card() {
        LinearLayout c = new LinearLayout(act);
        c.setOrientation(LinearLayout.VERTICAL);
        c.setBackground(Kit.round(Kit.CARD, 18, 0, 0));
        int p = Kit.px(16);
        c.setPadding(p, p, p, p);
        return c;
    }

    private static LinearLayout row() {
        LinearLayout r = new LinearLayout(act);
        r.setOrientation(LinearLayout.HORIZONTAL);
        r.setGravity(Gravity.CENTER_VERTICAL);
        r.setBackground(Kit.round(Kit.CARD, 16, 0, 0));
        r.setPadding(Kit.px(16), Kit.px(12), Kit.px(12), Kit.px(12));
        return r;
    }

    private static LinearLayout titleDesc(String title, String desc) {
        LinearLayout c = new LinearLayout(act);
        c.setOrientation(LinearLayout.VERTICAL);
        TextView t = Kit.text(title, 16, Kit.TEXT, true);
        t.setSingleLine(true);
        t.setEllipsize(TextUtils.TruncateAt.END);
        c.addView(t);
        if (desc != null && desc.length() > 0) c.addView(Kit.text(desc, 12, Kit.SUB, false));
        return c;
    }

    private static File scriptsDir() {
        String b = Native.baseDir();
        if (b == null || b.length() == 0) b = "/sdcard/S-Executor";
        File d = new File(b, "scripts");
        d.mkdirs();
        return d;
    }

    private static String clipText() {
        ClipboardManager cm = (ClipboardManager) act.getSystemService(Context.CLIPBOARD_SERVICE);
        if (cm == null || !cm.hasPrimaryClip()) return "";
        ClipData d = cm.getPrimaryClip();
        if (d == null || d.getItemCount() == 0) return "";
        CharSequence s = d.getItemAt(0).coerceToText(act);
        return s == null ? "" : s.toString();
    }

    private static void runCode(String name, String code) {
        if (code == null || code.trim().length() == 0) {
            Kit.toast("Kod boş");
            return;
        }
        Native.run(name, code);
        Kit.toast("Çalıştırıldı");
    }

    private static String cleanName(String n) {
        String s = n.trim().replaceAll("[^A-Za-z0-9_\\-. ]", "_");
        if (s.toLowerCase().endsWith(".lua")) s = s.substring(0, s.length() - 4);
        return s;
    }

    private static boolean saveScript(String rawName, String code) {
        String name = cleanName(rawName);
        if (name.length() == 0) { Kit.toast("Script adı gerekli"); return false; }
        if (code.trim().length() == 0) { Kit.toast("Kod boş"); return false; }
        File f = new File(scriptsDir(), name + ".lua");
        try {
            FileOutputStream out = new FileOutputStream(f);
            out.write(code.getBytes("UTF-8"));
            out.close();
        } catch (Exception e) {
            Kit.toast("Kaydedilemedi (depolama izni?)");
            return false;
        }
        Kit.toast("Kaydedildi: " + f.getName());
        return true;
    }

    // ------------------------------------------------------------ ana sayfa

    private static View pageHome() {
        LinearLayout col = new LinearLayout(act);
        col.setOrientation(LinearLayout.VERTICAL);
        col.setPadding(Kit.px(14), Kit.px(14), Kit.px(14), Kit.px(14));

        LinearLayout bar = new LinearLayout(act);
        bar.setOrientation(LinearLayout.HORIZONTAL);
        bar.setGravity(Gravity.CENTER_VERTICAL);
        bar.setBackground(Kit.round(Kit.CARD, 18, 0, 0));
        bar.setPadding(Kit.px(16), Kit.px(8), Kit.px(10), Kit.px(8));
        bar.addView(new Icons.IconView(act, Icons.SEARCH, Kit.SUB, 0), new LinearLayout.LayoutParams(Kit.px(24), Kit.px(24)));
        final EditText search = Kit.edit("Script ara...", false);
        search.setBackground(null);
        search.setText(homeFilter);
        bar.addView(search, Kit.lpm(0, WRAP, 1f, 8, 0, 8, 0));
        bar.addView(Kit.pill("UPLOAD", Kit.accent, Color.WHITE, new View.OnClickListener() {
            @Override public void onClick(View v) { showUpload(); }
        }));
        col.addView(bar);

        final LinearLayout list = new LinearLayout(act);
        list.setOrientation(LinearLayout.VERTICAL);
        ScrollView sv = new ScrollView(act);
        sv.addView(list);
        col.addView(sv, Kit.lpm(MATCH, 0, 1f, 0, 10, 0, 0));
        fillList(list);

        search.addTextChangedListener(new TextWatcher() {
            @Override public void beforeTextChanged(CharSequence s, int a, int b, int c) { }
            @Override public void onTextChanged(CharSequence s, int a, int b, int c) { }
            @Override public void afterTextChanged(Editable s) {
                homeFilter = s.toString();
                fillList(list);
            }
        });
        return col;
    }

    private static void fillList(final LinearLayout list) {
        list.removeAllViews();
        File[] files = scriptsDir().listFiles();
        if (files != null) {
            Arrays.sort(files, new Comparator<File>() {
                @Override public int compare(File a, File b) { return a.getName().compareToIgnoreCase(b.getName()); }
            });
        }
        String flt = homeFilter.trim().toLowerCase();
        int count = 0;
        if (files != null) {
            for (final File f : files) {
                String fn = f.getName();
                if (!f.isFile() || !fn.toLowerCase().endsWith(".lua")) continue;
                String nm = fn.substring(0, fn.length() - 4);
                if (flt.length() > 0 && !nm.toLowerCase().contains(flt)) continue;
                count++;
                LinearLayout r = row();
                TextView name = Kit.text(nm, 16, Kit.TEXT, true);
                name.setSingleLine(true);
                name.setEllipsize(TextUtils.TruncateAt.END);
                r.addView(name, Kit.lp(0, WRAP, 1f));

                final boolean[] armed = {false};
                final TextView del = Kit.pill("DELETE", Kit.CARD2, Kit.TEXT, null);
                del.setOnClickListener(new View.OnClickListener() {
                    @Override public void onClick(View v) {
                        if (!armed[0]) {
                            armed[0] = true;
                            del.setText("EMİN MİSİN?");
                            del.setBackground(Kit.round(Kit.DANGER, 12, 0, 0));
                            H.postDelayed(new Runnable() {
                                @Override public void run() {
                                    if (armed[0]) {
                                        armed[0] = false;
                                        del.setText("DELETE");
                                        del.setBackground(Kit.round(Kit.CARD2, 12, 0, 0));
                                    }
                                }
                            }, 3000);
                        } else {
                            f.delete();
                            fillList(list);
                        }
                    }
                });
                r.addView(del, Kit.lpm(WRAP, WRAP, 0f, 0, 0, 8, 0));
                r.addView(Kit.pill("EXECUTE", Kit.CARD2, Kit.TEXT, new View.OnClickListener() {
                    @Override public void onClick(View v) {
                        Native.runFile(f.getAbsolutePath());
                        Kit.toast("Çalıştırıldı: " + f.getName());
                    }
                }));
                list.addView(r, Kit.lpm(MATCH, WRAP, 0f, 0, 0, 0, 8));
            }
        }
        if (count == 0) {
            TextView t = Kit.text(flt.length() > 0 ? "Eşleşen script yok."
                    : "Henüz script yok. UPLOAD ile ekle ya da .lua dosyalarını "
                    + scriptsDir().getAbsolutePath() + " klasörüne at. Klasör boşsa depolama iznini kontrol et.",
                    13, Kit.SUB, false);
            t.setPadding(Kit.px(6), Kit.px(14), Kit.px(6), 0);
            list.addView(t);
        }
    }

    // ------------------------------------------------------------ UPLOAD katmani

    private static FrameLayout overlay() {
        FrameLayout o = new FrameLayout(act);
        o.setBackgroundColor(0xB8070910);
        o.setClickable(true);
        int p = Kit.px(18);
        o.setPadding(p, p, p, p);
        root.addView(o, new FrameLayout.LayoutParams(MATCH, MATCH));
        return o;
    }

    private static void removeOverlay(FrameLayout o) {
        hideIme();
        root.removeView(o);
    }

    private static void showUpload() {
        final FrameLayout o = overlay();
        int w = (int) Math.min(act.getResources().getDisplayMetrics().widthPixels * 0.80f, Kit.px(820));
        LinearLayout card = card();
        o.addView(card, new FrameLayout.LayoutParams(w, MATCH, Gravity.CENTER));

        LinearLayout head = new LinearLayout(act);
        head.setOrientation(LinearLayout.HORIZONTAL);
        head.setGravity(Gravity.CENTER_VERTICAL);
        head.addView(Kit.text("Script ekle", 20, Kit.TEXT, true), Kit.lp(0, WRAP, 1f));
        Icons.IconView x = new Icons.IconView(act, Icons.CLOSE, Kit.SUB, 0);
        x.setPadding(Kit.px(6), Kit.px(6), Kit.px(6), Kit.px(6));
        x.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { removeOverlay(o); }
        });
        head.addView(x, Kit.lp(Kit.px(34), Kit.px(34), 0f));
        card.addView(head);

        final EditText nameEt = Kit.edit("Script adı", false);
        card.addView(nameEt, Kit.lpm(MATCH, WRAP, 0f, 0, 12, 0, 0));
        final EditText codeEt = Kit.edit("Script yaz veya yapıştır...", true);
        card.addView(codeEt, Kit.lpm(MATCH, 0, 1f, 0, 10, 0, 0));

        LinearLayout btns = new LinearLayout(act);
        btns.setOrientation(LinearLayout.HORIZONTAL);
        btns.addView(Kit.pill("KAYDET", Kit.accent, Color.WHITE, new View.OnClickListener() {
            @Override public void onClick(View v) {
                if (saveScript(nameEt.getText().toString(), codeEt.getText().toString())) {
                    removeOverlay(o);
                    if (page == 0) showPage(0);
                }
            }
        }), Kit.lpm(WRAP, WRAP, 0f, 0, 0, 8, 0));
        btns.addView(Kit.pill("PANODAN YAPIŞTIR", Kit.CARD2, Kit.TEXT, new View.OnClickListener() {
            @Override public void onClick(View v) { codeEt.setText(clipText()); }
        }), Kit.lpm(WRAP, WRAP, 0f, 0, 0, 8, 0));
        btns.addView(Kit.pill("İPTAL", Kit.CARD2, Kit.TEXT, new View.OnClickListener() {
            @Override public void onClick(View v) { removeOverlay(o); }
        }));
        card.addView(btns, Kit.lpm(MATCH, WRAP, 0f, 0, 12, 0, 0));
    }

    private interface Callback {
        void run(String s);
    }

    private static void prompt(String title, String initial, final Callback cb) {
        final FrameLayout o = overlay();
        LinearLayout card = card();
        o.addView(card, new FrameLayout.LayoutParams(Kit.px(440), WRAP, Gravity.CENTER));
        card.addView(Kit.text(title, 18, Kit.TEXT, true));
        final EditText et = Kit.edit("", false);
        et.setText(initial);
        card.addView(et, Kit.lpm(MATCH, WRAP, 0f, 0, 12, 0, 0));
        LinearLayout btns = new LinearLayout(act);
        btns.addView(Kit.pill("TAMAM", Kit.accent, Color.WHITE, new View.OnClickListener() {
            @Override public void onClick(View v) {
                String s = et.getText().toString();
                removeOverlay(o);
                cb.run(s);
            }
        }), Kit.lpm(WRAP, WRAP, 0f, 0, 0, 8, 0));
        btns.addView(Kit.pill("İPTAL", Kit.CARD2, Kit.TEXT, new View.OnClickListener() {
            @Override public void onClick(View v) { removeOverlay(o); }
        }));
        card.addView(btns, Kit.lpm(MATCH, WRAP, 0f, 0, 12, 0, 0));
    }

    // ------------------------------------------------------------ editor (gecici)

    private static View pageEditor() {
        final FrameLayout page = new FrameLayout(act);
        LinearLayout rowL = new LinearLayout(act);
        rowL.setOrientation(LinearLayout.HORIZONTAL);
        rowL.setPadding(Kit.px(14), Kit.px(14), Kit.px(14), Kit.px(14));
        page.addView(rowL, new FrameLayout.LayoutParams(MATCH, MATCH));

        // sol kolon: durum + S-Mod
        LinearLayout left = new LinearLayout(act);
        left.setOrientation(LinearLayout.VERTICAL);
        rowL.addView(left, Kit.lpm(0, MATCH, 0.85f, 0, 0, 12, 0));

        LinearLayout status = card();
        status.addView(Kit.text("Durum", 22, Kit.TEXT, true));
        status.addView(Kit.text("Oyun ve motor bilgisi", 14, Kit.SUB, false));
        LinearLayout chips = new LinearLayout(act);
        chips.setOrientation(LinearLayout.HORIZONTAL);
        chips.setGravity(Gravity.CENTER);
        chips.setBackground(Kit.round(0xFF1A1D2B, 14, 0, 0));
        chips.setPadding(Kit.px(8), Kit.px(12), Kit.px(8), Kit.px(12));
        stFps = Kit.text("-- FPS", 13, Kit.accent, false);
        stTasks = Kit.text("0 görev", 13, Kit.accent, false);
        TextView lua = Kit.text("Lua 5.4", 13, Kit.accent, false);
        chips.addView(stFps, Kit.lp(0, WRAP, 1f));
        chips.addView(stTasks, Kit.lp(0, WRAP, 1f));
        chips.addView(lua, Kit.lp(0, WRAP, 1f));
        for (int i = 0; i < chips.getChildCount(); i++) ((TextView) chips.getChildAt(i)).setGravity(Gravity.CENTER);
        status.addView(chips, Kit.lpm(MATCH, WRAP, 0f, 0, 14, 0, 0));
        left.addView(status, Kit.lpm(MATCH, WRAP, 0f, 0, 0, 0, 12));

        LinearLayout mod = card();
        mod.addView(Kit.text("S-Mod'u dene!", 20, Kit.TEXT, true));
        LinearLayout inner = new LinearLayout(act);
        inner.setOrientation(LinearLayout.VERTICAL);
        inner.setBackground(Kit.round(0xFF1A1D2B, 12, 0, 0));
        inner.setPadding(Kit.px(14), Kit.px(14), Kit.px(14), Kit.px(14));
        inner.addView(Kit.text("S-MOD", 15, Kit.TEXT, true));
        inner.addView(Kit.text("Lua arayüzü: ölümsüzlük, silah, araç, uçuş ve daha fazlası. Dokun, ekranda pencere açılsın.",
                13, Kit.SUB, false));
        inner.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                Native.runBuiltin("smod");
                Kit.toast("S-Mod açıldı");
            }
        });
        mod.addView(inner, Kit.lpm(MATCH, WRAP, 0f, 0, 12, 0, 0));
        left.addView(mod, new LinearLayout.LayoutParams(MATCH, WRAP));

        // sag: editor karti
        LinearLayout ed = card();
        ed.setPadding(Kit.px(12), Kit.px(12), Kit.px(12), Kit.px(12));
        rowL.addView(ed, Kit.lp(0, MATCH, 2f));

        LinearLayout top = new LinearLayout(act);
        top.setOrientation(LinearLayout.HORIZONTAL);
        top.setGravity(Gravity.CENTER_VERTICAL);
        HorizontalScrollView hs = new HorizontalScrollView(act);
        hs.setHorizontalScrollBarEnabled(false);
        tabBar = new LinearLayout(act);
        tabBar.setOrientation(LinearLayout.HORIZONTAL);
        tabBar.setGravity(Gravity.CENTER_VERTICAL);
        hs.addView(tabBar);
        top.addView(hs, Kit.lp(0, WRAP, 1f));

        final LinearLayout menu = new LinearLayout(act);
        menu.setOrientation(LinearLayout.VERTICAL);
        menu.setBackground(Kit.round(0xFF262A3D, 14, Kit.LINE, 1));
        menu.setPadding(Kit.px(6), Kit.px(6), Kit.px(6), Kit.px(6));
        menu.setVisibility(View.GONE);
        menuItem(menu, "Panodan yapıştır", new Runnable() {
            @Override public void run() { if (edEt != null) edEt.setText(clipText()); }
        });
        menuItem(menu, "Scripts'e kaydet", new Runnable() {
            @Override public void run() {
                Tab t = tabs.get(tabCur);
                if (saveScript(t.name, t.code)) { }
            }
        });
        menuItem(menu, "Sekmeyi yeniden adlandır", new Runnable() {
            @Override public void run() {
                prompt("Sekme adı", tabs.get(tabCur).name, new Callback() {
                    @Override public void run(String s) {
                        String n = s.trim();
                        if (n.length() == 0) return;
                        if (!n.toLowerCase().endsWith(".lua")) n += ".lua";
                        tabs.get(tabCur).name = n;
                        renderTabs();
                    }
                });
            }
        });
        Icons.IconView dots = new Icons.IconView(act, Icons.DOTS, Kit.SUB, 0);
        dots.setPadding(Kit.px(10), Kit.px(8), Kit.px(10), Kit.px(8));
        dots.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                menu.setVisibility(menu.getVisibility() == View.VISIBLE ? View.GONE : View.VISIBLE);
            }
        });
        top.addView(dots, Kit.lp(Kit.px(42), Kit.px(40), 0f));
        ed.addView(top);

        View div = new View(act);
        div.setBackgroundColor(Kit.LINE);
        ed.addView(div, Kit.lpm(MATCH, 1, 0f, 0, 8, 0, 8));

        edEt = Kit.edit("-- Lua kodu", true);
        edEt.setBackground(null);
        ed.addView(edEt, Kit.lp(MATCH, 0, 1f));
        edEt.addTextChangedListener(new TextWatcher() {
            @Override public void beforeTextChanged(CharSequence s, int a, int b, int c) { }
            @Override public void onTextChanged(CharSequence s, int a, int b, int c) { }
            @Override public void afterTextChanged(Editable s) {
                if (!edLoading && tabCur < tabs.size()) tabs.get(tabCur).code = s.toString();
            }
        });

        LinearLayout btns = new LinearLayout(act);
        btns.setOrientation(LinearLayout.HORIZONTAL);
        btns.addView(Kit.outlined("EXECUTE", Kit.accent, new View.OnClickListener() {
            @Override public void onClick(View v) {
                Tab t = tabs.get(tabCur);
                runCode(t.name, edEt.getText().toString());
            }
        }), Kit.lpm(0, WRAP, 1f, 0, 0, 8, 0));
        btns.addView(Kit.outlined("CLEAR", 0xFF3A3F57, new View.OnClickListener() {
            @Override public void onClick(View v) { edEt.setText(""); }
        }), Kit.lpm(0, WRAP, 1f, 0, 0, 8, 0));
        btns.addView(Kit.outlined("EXECUTE CLIPBOARD", 0xFF3A3F57, new View.OnClickListener() {
            @Override public void onClick(View v) { runCode("pano", clipText()); }
        }), Kit.lp(0, WRAP, 1.7f));
        ed.addView(btns, Kit.lpm(MATCH, WRAP, 0f, 0, 10, 0, 0));

        FrameLayout.LayoutParams mp = new FrameLayout.LayoutParams(WRAP, WRAP, Gravity.TOP | Gravity.END);
        mp.setMargins(0, Kit.px(62), Kit.px(26), 0);
        page.addView(menu, mp);

        renderTabs();
        loadEditor();
        return page;
    }

    private static void menuItem(final LinearLayout menu, String label, final Runnable action) {
        TextView t = Kit.text(label, 14, Kit.TEXT, true);
        t.setPadding(Kit.px(14), Kit.px(10), Kit.px(18), Kit.px(10));
        t.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                menu.setVisibility(View.GONE);
                action.run();
            }
        });
        menu.addView(t);
    }

    private static void loadEditor() {
        if (edEt == null) return;
        edLoading = true;
        edEt.setText(tabs.get(tabCur).code);
        edLoading = false;
    }

    private static void renderTabs() {
        if (tabBar == null) return;
        tabBar.removeAllViews();
        for (int i = 0; i < tabs.size(); i++) {
            final int idx = i;
            boolean sel = i == tabCur;
            LinearLayout chip = new LinearLayout(act);
            chip.setOrientation(LinearLayout.HORIZONTAL);
            chip.setGravity(Gravity.CENTER_VERTICAL);
            chip.setBackground(Kit.round(sel ? Kit.CARD2 : 0x00000000, 12, 0, 0));
            chip.setPadding(Kit.px(14), Kit.px(8), Kit.px(8), Kit.px(8));
            chip.addView(Kit.text(tabs.get(i).name, 14, sel ? Kit.TEXT : Kit.SUB, true));
            Icons.IconView x = new Icons.IconView(act, Icons.CLOSE, Kit.SUB, 0);
            x.setPadding(Kit.px(3), Kit.px(3), Kit.px(3), Kit.px(3));
            x.setOnClickListener(new View.OnClickListener() {
                @Override public void onClick(View v) { closeTab(idx); }
            });
            chip.addView(x, Kit.lpm(Kit.px(22), Kit.px(22), 0f, 8, 0, 0, 0));
            chip.setOnClickListener(new View.OnClickListener() {
                @Override public void onClick(View v) {
                    tabCur = idx;
                    loadEditor();
                    renderTabs();
                }
            });
            tabBar.addView(chip, Kit.lpm(WRAP, WRAP, 0f, 0, 0, 6, 0));
        }
        FrameLayout plus = new FrameLayout(act);
        plus.setBackground(Kit.round(Kit.CARD2, 12, 0, 0));
        Icons.IconView pi = new Icons.IconView(act, Icons.PLUS, Kit.TEXT, 0);
        pi.setPadding(Kit.px(9), Kit.px(9), Kit.px(9), Kit.px(9));
        plus.addView(pi, new FrameLayout.LayoutParams(MATCH, MATCH));
        plus.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                tabs.add(new Tab("script" + (nextTab++) + ".lua", ""));
                tabCur = tabs.size() - 1;
                loadEditor();
                renderTabs();
            }
        });
        tabBar.addView(plus, Kit.lp(Kit.px(36), Kit.px(36), 0f));
    }

    private static void closeTab(int idx) {
        if (tabs.size() <= 1) {
            tabs.get(0).code = "";
        } else {
            tabs.remove(idx);
            if (tabCur >= tabs.size()) tabCur = tabs.size() - 1;
            else if (idx < tabCur) tabCur--;
        }
        loadEditor();
        renderTabs();
    }

    // ------------------------------------------------------------ S-Menu

    private static View pageSMenu() {
        LinearLayout col = new LinearLayout(act);
        col.setOrientation(LinearLayout.VERTICAL);
        col.setPadding(Kit.px(14), Kit.px(14), Kit.px(14), Kit.px(14));
        col.addView(Kit.text("S-Menu", 22, Kit.TEXT, true));
        col.addView(Kit.text("Hazır Lua scriptleri. Daha fazlası için Editör sayfasındaki S-Mod kartına bak.", 12, Kit.SUB, false));

        ScrollView sv = new ScrollView(act);
        LinearLayout list = new LinearLayout(act);
        list.setOrientation(LinearLayout.VERTICAL);
        sv.addView(list);

        for (int i = 0; i < SMenu.TOGGLES.length; i++) {
            final int idx = i;
            final String[] t = SMenu.TOGGLES[i];
            LinearLayout r = row();
            r.addView(titleDesc(t[0], t[1]), Kit.lp(0, WRAP, 1f));
            r.addView(Kit.pill(toggleState[i] ? "AÇIK" : "KAPALI",
                    toggleState[i] ? Kit.accent : Kit.CARD2, toggleState[i] ? Color.WHITE : Kit.TEXT,
                    new View.OnClickListener() {
                        @Override public void onClick(View v) {
                            toggleState[idx] = !toggleState[idx];
                            Native.run("S-Menu: " + t[0], toggleState[idx] ? t[2] : t[3]);
                            showPage(2);
                        }
                    }));
            list.addView(r, Kit.lpm(MATCH, WRAP, 0f, 0, 0, 0, 8));
        }
        for (final String[] it : SMenu.ITEMS) {
            LinearLayout r = row();
            r.addView(titleDesc(it[0], it[1]), Kit.lp(0, WRAP, 1f));
            r.addView(Kit.pill("EXECUTE", Kit.CARD2, Kit.TEXT, new View.OnClickListener() {
                @Override public void onClick(View v) {
                    Native.run("S-Menu: " + it[0], it[2]);
                    Kit.toast(it[0]);
                }
            }));
            list.addView(r, Kit.lpm(MATCH, WRAP, 0f, 0, 0, 0, 8));
        }
        col.addView(sv, Kit.lpm(MATCH, 0, 1f, 0, 10, 0, 0));
        return col;
    }


    // ------------------------------------------------------------ arabalarim

    private static View pageCars() {
        LinearLayout col = new LinearLayout(act);
        col.setOrientation(LinearLayout.VERTICAL);
        col.setPadding(Kit.px(14), Kit.px(14), Kit.px(14), Kit.px(14));

        LinearLayout head = new LinearLayout(act);
        head.setOrientation(LinearLayout.HORIZONTAL);
        head.setGravity(Gravity.CENTER_VERTICAL);
        head.addView(Kit.text("Arabalarım", 22, Kit.TEXT, true), Kit.lp(0, WRAP, 1f));
        head.addView(Kit.pill("+ ARABA EKLE", Kit.accent, Color.WHITE, new View.OnClickListener() {
            @Override public void onClick(View v) { showZipPicker(); }
        }));
        col.addView(head);
        col.addView(Kit.text("Aktif edilen araç, o model oyunda bir sonraki yüklenişinde devreye girer. "
                + "Hemen görünmezse oyunu kapatıp aç. İlk denemede DOKU kapalı kalsın (sadece model değişir); "
                + "PC dokuları Android'de oyunu çökertebilir. Çok büyük (15 MB+) modeller oyunu yavaşlatabilir.",
                12, Kit.SUB, false));

        ScrollView sv = new ScrollView(act);
        LinearLayout list = new LinearLayout(act);
        list.setOrientation(LinearLayout.VERTICAL);
        sv.addView(list);

        ArrayList<CarStore.Car> cars = CarStore.list();
        if (cars.isEmpty()) {
            TextView t = Kit.text("Henüz araç yok. + ARABA EKLE ile .dff ve .txd içeren bir zip seç.", 13, Kit.SUB, false);
            t.setPadding(Kit.px(4), Kit.px(14), 0, 0);
            list.addView(t);
        }
        for (final CarStore.Car c : cars) {
            LinearLayout card = card();
            LinearLayout top = new LinearLayout(act);
            top.setOrientation(LinearLayout.HORIZONTAL);
            top.setGravity(Gravity.CENTER_VERTICAL);
            TextView nm = Kit.text(c.display, 17, Kit.TEXT, true);
            nm.setSingleLine(true);
            nm.setEllipsize(TextUtils.TruncateAt.END);
            top.addView(nm, Kit.lp(0, WRAP, 1f));
            TextView st = Kit.pill(c.active ? "AKTİF" : "PASİF", c.active ? Kit.accent : Kit.CARD2,
                    c.active ? Color.WHITE : Kit.SUB, null);
            st.setPadding(Kit.px(12), Kit.px(5), Kit.px(12), Kit.px(5));
            top.addView(st);
            card.addView(top);

            String target = c.model >= 400 ? Vehicles.display(c.model) + " (" + c.model + ")" : "seçilmedi";
            card.addView(Kit.text("Hedef: " + target + "  \u2022  DFF " + CarStore.sizeOf(c.dff)
                    + "  \u2022  TXD " + CarStore.sizeOf(c.txd), 12, Kit.SUB, false));

            LinearLayout btns = new LinearLayout(act);
            btns.setOrientation(LinearLayout.HORIZONTAL);
            btns.addView(Kit.pill(c.active ? "PASİF YAP" : "AKTİF ET", c.active ? Kit.CARD2 : Kit.accent,
                    c.active ? Kit.TEXT : Color.WHITE, new View.OnClickListener() {
                @Override public void onClick(View v) {
                    if (!c.active && c.model < 400) { Kit.toast("Önce HEDEF ile hangi aracın yerine geçeceğini seç"); return; }
                    boolean was = c.active;
                    CarStore.setActive(c, !was);
                    Kit.toast(was ? "Pasif yapıldı" : "Aktif edildi. Araç yüklenince devreye girer.");
                    showPage(3);
                }
            }), Kit.lpm(WRAP, WRAP, 0f, 0, 0, 8, 0));
            btns.addView(Kit.pill("SPAWN", Kit.CARD2, Kit.TEXT, new View.OnClickListener() {
                @Override public void onClick(View v) {
                    if (c.model < 400) { Kit.toast("Hedef araç seçilmedi"); return; }
                    Native.run("spawn", "spawnCar(" + c.model + ")");
                }
            }), Kit.lpm(WRAP, WRAP, 0f, 0, 0, 8, 0));
            if (c.txd != null) {
                btns.addView(Kit.pill(c.tex ? "DOKU: AÇIK" : "DOKU: KAPALI", c.tex ? Kit.accent : Kit.CARD2,
                        c.tex ? Color.WHITE : Kit.TEXT, new View.OnClickListener() {
                    @Override public void onClick(View v) {
                        CarStore.setTex(c, !c.tex);
                        Kit.toast(!c.tex ? "Doku kapatıldı" : "Doku açıldı (çökerse kapat)");
                        showPage(3);
                    }
                }), Kit.lpm(WRAP, WRAP, 0f, 0, 0, 8, 0));
            }
            btns.addView(Kit.pill("HEDEF", Kit.CARD2, Kit.TEXT, new View.OnClickListener() {
                @Override public void onClick(View v) {
                    showVehiclePicker(new Callback() {
                        @Override public void run(String s) {
                            CarStore.setModel(c, Integer.parseInt(s));
                            showPage(3);
                        }
                    });
                }
            }), Kit.lpm(WRAP, WRAP, 0f, 0, 0, 8, 0));
            final boolean[] armed = {false};
            final TextView del = Kit.pill("SİL", Kit.CARD2, Kit.TEXT, null);
            del.setOnClickListener(new View.OnClickListener() {
                @Override public void onClick(View v) {
                    if (!armed[0]) {
                        armed[0] = true;
                        del.setText("EMİN MİSİN?");
                        del.setBackground(Kit.round(Kit.DANGER, 12, 0, 0));
                    } else {
                        CarStore.delete(c);
                        showPage(3);
                    }
                }
            });
            btns.addView(del);
            card.addView(btns, Kit.lpm(MATCH, WRAP, 0f, 0, 12, 0, 0));
            list.addView(card, Kit.lpm(MATCH, WRAP, 0f, 0, 0, 0, 10));
        }
        col.addView(sv, Kit.lpm(MATCH, 0, 1f, 0, 10, 0, 0));
        return col;
    }

    // ------------------------------------------------------------ zip secici

    private static File startDir() {
        File d = new File(android.os.Environment.getExternalStorageDirectory(), "Download");
        if (d.isDirectory()) return d;
        return android.os.Environment.getExternalStorageDirectory();
    }

    private static void showZipPicker() {
        final FrameLayout o = overlay();
        int w = (int) Math.min(act.getResources().getDisplayMetrics().widthPixels * 0.80f, Kit.px(820));
        LinearLayout card = card();
        o.addView(card, new FrameLayout.LayoutParams(w, MATCH, Gravity.CENTER));

        LinearLayout head = new LinearLayout(act);
        head.setOrientation(LinearLayout.HORIZONTAL);
        head.setGravity(Gravity.CENTER_VERTICAL);
        head.addView(Kit.text("Araç zip'i seç", 20, Kit.TEXT, true), Kit.lp(0, WRAP, 1f));
        Icons.IconView x = new Icons.IconView(act, Icons.CLOSE, Kit.SUB, 0);
        x.setPadding(Kit.px(6), Kit.px(6), Kit.px(6), Kit.px(6));
        x.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { removeOverlay(o); }
        });
        head.addView(x, Kit.lp(Kit.px(34), Kit.px(34), 0f));
        card.addView(head);

        final TextView pathTv = Kit.text("", 12, Kit.SUB, false);
        card.addView(pathTv, Kit.lpm(MATCH, WRAP, 0f, 0, 6, 0, 6));

        final File[] cur = {startDir()};
        final LinearLayout list = new LinearLayout(act);
        list.setOrientation(LinearLayout.VERTICAL);
        final Runnable[] refresh = new Runnable[1];

        LinearLayout quick = new LinearLayout(act);
        quick.setOrientation(LinearLayout.HORIZONTAL);
        String[][] spots = {{"İndirilenler", "Download"}, {"Depolama", ""}, {"S-Executor", "S-Executor/cars"}};
        for (final String[] sp : spots) {
            quick.addView(Kit.pill(sp[0], Kit.CARD2, Kit.TEXT, new View.OnClickListener() {
                @Override public void onClick(View v) {
                    File base = android.os.Environment.getExternalStorageDirectory();
                    File d = sp[1].length() == 0 ? base : new File(base, sp[1]);
                    if (d.isDirectory()) { cur[0] = d; refresh[0].run(); }
                    else Kit.toast("Klasör yok");
                }
            }), Kit.lpm(WRAP, WRAP, 0f, 0, 0, 8, 0));
        }
        card.addView(quick);

        ScrollView sv = new ScrollView(act);
        sv.addView(list);
        card.addView(sv, Kit.lpm(MATCH, 0, 1f, 0, 10, 0, 0));

        refresh[0] = new Runnable() {
            @Override public void run() {
                list.removeAllViews();
                final File d = cur[0];
                pathTv.setText(d.getAbsolutePath());
                File parent = d.getParentFile();
                if (parent != null) {
                    addPickRow(list, Icons.FOLDER, "..  (üst klasör)", new Runnable() {
                        @Override public void run() { cur[0] = d.getParentFile(); refresh[0].run(); }
                    });
                }
                File[] fs = d.listFiles();
                if (fs == null) {
                    list.addView(Kit.text("Klasör okunamadı. Depolama iznini kontrol et.", 13, Kit.DANGER, false));
                    return;
                }
                Arrays.sort(fs, new Comparator<File>() {
                    @Override public int compare(File a, File b) {
                        if (a.isDirectory() != b.isDirectory()) return a.isDirectory() ? -1 : 1;
                        return a.getName().compareToIgnoreCase(b.getName());
                    }
                });
                int shown = 0;
                for (final File f : fs) {
                    if (f.getName().startsWith(".")) continue;
                    if (f.isDirectory()) {
                        addPickRow(list, Icons.FOLDER, f.getName(), new Runnable() {
                            @Override public void run() { cur[0] = f; refresh[0].run(); }
                        });
                        shown++;
                    } else if (f.getName().toLowerCase().endsWith(".zip")) {
                        addPickRow(list, Icons.CAR, f.getName() + "   (" + CarStore.sizeOf(f) + ")", new Runnable() {
                            @Override public void run() { removeOverlay(o); importZip(f); }
                        });
                        shown++;
                    }
                }
                if (shown == 0) list.addView(Kit.text("Bu klasörde zip ya da alt klasör yok.", 13, Kit.SUB, false));
            }
        };
        refresh[0].run();
    }

    private static void addPickRow(LinearLayout list, int icon, String label, final Runnable action) {
        LinearLayout r = row();
        Icons.IconView ic = new Icons.IconView(act, icon, Kit.accent, 0);
        r.addView(ic, Kit.lpm(Kit.px(24), Kit.px(24), 0f, 0, 0, 12, 0));
        TextView t = Kit.text(label, 14, Kit.TEXT, true);
        t.setSingleLine(true);
        t.setEllipsize(TextUtils.TruncateAt.MIDDLE);
        r.addView(t, Kit.lp(0, WRAP, 1f));
        r.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { action.run(); }
        });
        list.addView(r, Kit.lpm(MATCH, WRAP, 0f, 0, 0, 0, 6));
    }

    private static void importZip(final File zip) {
        Kit.toast("İçe aktarılıyor, bekle...");
        new Thread(new Runnable() {
            @Override public void run() {
                String msg;
                try {
                    msg = CarStore.importZip(zip);
                } catch (Throwable t) {
                    msg = "Aktarılamadı: " + t.getMessage();
                }
                final String m = msg;
                act.runOnUiThread(new Runnable() {
                    @Override public void run() {
                        Kit.toast(m);
                        if (panelOpen && page == 3) showPage(3);
                        else if (panelOpen) showPage(3);
                    }
                });
            }
        }).start();
    }

    // ------------------------------------------------------------ hedef arac secici

    private static void showVehiclePicker(final Callback cb) {
        final FrameLayout o = overlay();
        int w = (int) Math.min(act.getResources().getDisplayMetrics().widthPixels * 0.70f, Kit.px(700));
        LinearLayout card = card();
        o.addView(card, new FrameLayout.LayoutParams(w, MATCH, Gravity.CENTER));

        LinearLayout head = new LinearLayout(act);
        head.setOrientation(LinearLayout.HORIZONTAL);
        head.setGravity(Gravity.CENTER_VERTICAL);
        head.addView(Kit.text("Hangi aracın yerine geçsin?", 18, Kit.TEXT, true), Kit.lp(0, WRAP, 1f));
        Icons.IconView x = new Icons.IconView(act, Icons.CLOSE, Kit.SUB, 0);
        x.setPadding(Kit.px(6), Kit.px(6), Kit.px(6), Kit.px(6));
        x.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { removeOverlay(o); }
        });
        head.addView(x, Kit.lp(Kit.px(34), Kit.px(34), 0f));
        card.addView(head);

        final EditText search = Kit.edit("Ara (örn. infernus, sultan, 411)", false);
        card.addView(search, Kit.lpm(MATCH, WRAP, 0f, 0, 10, 0, 0));

        final LinearLayout list = new LinearLayout(act);
        list.setOrientation(LinearLayout.VERTICAL);
        ScrollView sv = new ScrollView(act);
        sv.addView(list);
        card.addView(sv, Kit.lpm(MATCH, 0, 1f, 0, 10, 0, 0));

        final Runnable fill = new Runnable() {
            @Override public void run() {
                list.removeAllViews();
                String q = search.getText().toString().trim().toLowerCase();
                for (int id = 400; id < 400 + Vehicles.count(); id++) {
                    final int mid = id;
                    String label = id + "  \u2022  " + Vehicles.display(id) + "  (" + Vehicles.img(id) + ")";
                    if (q.length() > 0 && !label.toLowerCase().contains(q)) continue;
                    TextView t = Kit.text(label, 14, Kit.TEXT, false);
                    t.setPadding(Kit.px(12), Kit.px(10), Kit.px(12), Kit.px(10));
                    t.setBackground(Kit.round(Kit.CARD2, 10, 0, 0));
                    t.setOnClickListener(new View.OnClickListener() {
                        @Override public void onClick(View v) {
                            removeOverlay(o);
                            cb.run(String.valueOf(mid));
                        }
                    });
                    list.addView(t, Kit.lpm(MATCH, WRAP, 0f, 0, 0, 0, 5));
                }
            }
        };
        fill.run();
        search.addTextChangedListener(new TextWatcher() {
            @Override public void beforeTextChanged(CharSequence s, int a, int b, int c) { }
            @Override public void onTextChanged(CharSequence s, int a, int b, int c) { }
            @Override public void afterTextChanged(Editable s) { fill.run(); }
        });
    }

    // ------------------------------------------------------------ konsol

    private static View pageConsole() {
        LinearLayout col = new LinearLayout(act);
        col.setOrientation(LinearLayout.VERTICAL);
        col.setPadding(Kit.px(14), Kit.px(14), Kit.px(14), Kit.px(14));

        LinearLayout head = new LinearLayout(act);
        head.setOrientation(LinearLayout.HORIZONTAL);
        head.setGravity(Gravity.CENTER_VERTICAL);
        head.addView(Kit.text("Konsol", 22, Kit.TEXT, true), Kit.lp(0, WRAP, 1f));
        head.addView(Kit.pill("CLEAR", Kit.CARD2, Kit.TEXT, new View.OnClickListener() {
            @Override public void onClick(View v) {
                Native.clearLog();
                lastLog = "";
                if (consoleTv != null) consoleTv.setText("");
            }
        }));
        col.addView(head);

        LinearLayout box = card();
        consoleSv = new ScrollView(act);
        consoleTv = Kit.text("", 12, 0xFFC9CEE6, false);
        consoleTv.setTypeface(android.graphics.Typeface.MONOSPACE);
        consoleTv.setTextIsSelectable(true);
        consoleSv.addView(consoleTv);
        box.addView(consoleSv, new LinearLayout.LayoutParams(MATCH, MATCH));
        col.addView(box, Kit.lpm(MATCH, 0, 1f, 0, 10, 0, 0));
        lastLog = "";
        slowTickConsoleNow();
        return col;
    }

    private static void slowTickConsoleNow() {
        if (consoleTv == null) return;
        String log = Native.getLog();
        lastLog = log;
        consoleTv.setText(log);
        consoleSv.post(new Runnable() {
            @Override public void run() { consoleSv.fullScroll(View.FOCUS_DOWN); }
        });
    }

    // ------------------------------------------------------------ ayarlar

    private static View pageSettings() {
        LinearLayout col = new LinearLayout(act);
        col.setOrientation(LinearLayout.VERTICAL);
        col.setPadding(Kit.px(14), Kit.px(14), Kit.px(14), Kit.px(14));
        col.addView(Kit.text("Ayarlar", 22, Kit.TEXT, true));

        ScrollView sv = new ScrollView(act);
        LinearLayout list = new LinearLayout(act);
        list.setOrientation(LinearLayout.VERTICAL);
        sv.addView(list);

        LinearLayout theme = card();
        theme.addView(Kit.text("Tema rengi", 16, Kit.TEXT, true));
        LinearLayout sw = new LinearLayout(act);
        sw.setOrientation(LinearLayout.HORIZONTAL);
        for (final int c : THEMES) {
            View dot = new View(act);
            GradientDrawable g = new GradientDrawable();
            g.setShape(GradientDrawable.OVAL);
            g.setColor(c);
            if (c == Kit.accent) g.setStroke(Kit.px(3), Color.WHITE);
            dot.setBackground(g);
            dot.setOnClickListener(new View.OnClickListener() {
                @Override public void onClick(View v) {
                    Kit.accent = c;
                    prefs.edit().putInt("accent", c).apply();
                    rebuildPanel();
                }
            });
            sw.addView(dot, Kit.lpm(Kit.px(38), Kit.px(38), 0f, 0, 0, 12, 0));
        }
        theme.addView(sw, Kit.lpm(MATCH, WRAP, 0f, 0, 12, 0, 0));
        list.addView(theme, Kit.lpm(MATCH, WRAP, 0f, 0, 12, 0, 0));

        LinearLayout carCard = card();
        carCard.addView(Kit.text("Kendi arabanı ekle", 16, Kit.TEXT, true));
        carCard.addView(Kit.text("İçinde .dff ve .txd olan araç zip'ini seç, otomatik aktarılır. Sonra Arabalarım sayfasından aktif edersin.",
                12, Kit.SUB, false));
        LinearLayout carBtns = new LinearLayout(act);
        carBtns.setOrientation(LinearLayout.HORIZONTAL);
        carBtns.addView(Kit.pill("ZIP SEÇ", Kit.accent, Color.WHITE, new View.OnClickListener() {
            @Override public void onClick(View v) { showZipPicker(); }
        }), Kit.lpm(WRAP, WRAP, 0f, 0, 0, 8, 0));
        carBtns.addView(Kit.pill("ARABALARIM", Kit.CARD2, Kit.TEXT, new View.OnClickListener() {
            @Override public void onClick(View v) { showPage(3); }
        }));
        carCard.addView(carBtns, Kit.lpm(MATCH, WRAP, 0f, 0, 12, 0, 0));
        list.addView(carCard, Kit.lpm(MATCH, WRAP, 0f, 0, 10, 0, 0));

        LinearLayout win = row();
        win.addView(titleDesc("Lua pencereleri", "Ekrandaki tüm Lua arayüz pencerelerini kapat"), Kit.lp(0, WRAP, 1f));
        win.addView(Kit.pill("KAPAT", Kit.CARD2, Kit.TEXT, new View.OnClickListener() {
            @Override public void onClick(View v) { LuaUi.closeAll(); }
        }));
        list.addView(win, Kit.lpm(MATCH, WRAP, 0f, 0, 10, 0, 0));

        LinearLayout c1 = row();
        c1.addView(titleDesc("Ekran kaydı", "Oyunu panel içinden kaydet"), Kit.lp(0, WRAP, 1f));
        c1.addView(Kit.text("Yakında", 12, Kit.SUB, true));
        list.addView(c1, Kit.lpm(MATCH, WRAP, 0f, 0, 10, 0, 0));

        LinearLayout c2 = row();
        c2.addView(titleDesc("Araç seçme menüsü", "Gelişmiş ve modern 3D arayüz"), Kit.lp(0, WRAP, 1f));
        c2.addView(Kit.text("Yakında", 12, Kit.SUB, true));
        list.addView(c2, Kit.lpm(MATCH, WRAP, 0f, 0, 10, 0, 0));

        boolean ok = scriptsDir().canWrite();
        TextView info = Kit.text("S-Executor 0.3  \u2022  Lua 5.4\nKlasör: " + scriptsDir().getParent()
                + "\nDepolama: " + (ok ? "yazılabilir" : "İZİN GEREKLİ (uygulama izinlerinden depolamayı aç)"),
                12, ok ? Kit.SUB : 0xFFFF8A80, false);
        info.setPadding(Kit.px(4), Kit.px(14), 0, 0);
        list.addView(info);

        col.addView(sv, Kit.lpm(MATCH, 0, 1f, 0, 10, 0, 0));
        return col;
    }
}
