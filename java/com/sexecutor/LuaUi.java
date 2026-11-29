package com.sexecutor;

import android.graphics.Color;
import android.util.DisplayMetrics;
import android.view.Gravity;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.widget.FrameLayout;
import android.widget.LinearLayout;
import android.widget.TextView;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.Iterator;
import java.util.LinkedHashMap;
import java.util.Map;

/**
 * Lua'nin ui_* fonksiyonlarindan gelen kare metnini gercek pencerelere cevirir.
 * Pencereler surukle-birak, kucult (-) ve kapat (x) destekler.
 */
final class LuaUi {
    private static FrameLayout layer;
    private static final LinkedHashMap<String, Win> wins = new LinkedHashMap<String, Win>();
    private static int created = 0;

    private static final class Item {
        char type;
        String id;
        TextView label;
        View view;
    }

    private static final class Win {
        String title;
        FrameLayout frame;
        Widgets.MaxHeightScrollView sv;
        LinearLayout body;
        Icons.IconView minIcon;
        boolean minimized;
        boolean joinNext;
        String sig = "";
        final ArrayList<Item> items = new ArrayList<Item>();
    }

    static void init(FrameLayout l) {
        layer = l;
    }

    static void closeAll() {
        ArrayList<String> titles = new ArrayList<String>(wins.keySet());
        for (String t : titles) closeWin(t);
    }

    private static void closeWin(String title) {
        Win w = wins.remove(title);
        if (w == null) return;
        Native.uiEvent("close", title, "");
        layer.removeView(w.frame);
    }

    /** UI thread'inde cagrilir. frame: native'den gelen kare metni. */
    static void applyFrame(String frame) {
        if (layer == null) return;
        ArrayList<String> order = new ArrayList<String>();
        HashMap<String, ArrayList<String[]>> parsed = new HashMap<String, ArrayList<String[]>>();
        ArrayList<String[]> cur = null;
        if (frame != null && frame.length() > 0) {
            for (String line : frame.split("\n")) {
                if (line.length() == 0) continue;
                String[] p = line.split("\t", -1);
                if (p[0].equals("W")) {
                    String t = p.length > 1 ? p[1] : "?";
                    cur = new ArrayList<String[]>();
                    parsed.put(t, cur);
                    order.add(t);
                } else if (cur != null) {
                    cur.add(p);
                }
            }
        }

        for (Iterator<Map.Entry<String, Win>> it = wins.entrySet().iterator(); it.hasNext(); ) {
            Map.Entry<String, Win> e = it.next();
            if (!parsed.containsKey(e.getKey())) {
                layer.removeView(e.getValue().frame);
                it.remove();
            }
        }
        for (String t : order) {
            Win w = wins.get(t);
            if (w == null) {
                w = createWin(t);
                wins.put(t, w);
            }
            update(w, parsed.get(t));
        }
    }

    // ------------------------------------------------------------ pencere

    private static Win createWin(final String title) {
        final Win w = new Win();
        w.title = title;

        w.frame = new FrameLayout(Kit.act);
        LinearLayout box = new LinearLayout(Kit.act);
        box.setOrientation(LinearLayout.VERTICAL);
        box.setBackground(Kit.round(0xF5171A27, 16, Kit.LINE, 1));

        LinearLayout bar = new LinearLayout(Kit.act);
        bar.setOrientation(LinearLayout.HORIZONTAL);
        bar.setGravity(Gravity.CENTER_VERTICAL);
        bar.setPadding(Kit.px(14), Kit.px(6), Kit.px(8), Kit.px(6));
        bar.setBackground(Kit.round(0xFF1E2130, 16, 0, 0));

        TextView t = Kit.text(title, 14, Kit.TEXT, true);
        t.setSingleLine(true);
        bar.addView(t, Kit.lp(0, Kit.WRAP, 1f));

        w.minIcon = new Icons.IconView(Kit.act, Icons.MINUS, Kit.SUB, 0);
        w.minIcon.setPadding(Kit.px(6), Kit.px(6), Kit.px(6), Kit.px(6));
        bar.addView(w.minIcon, Kit.lpm(Kit.px(30), Kit.px(30), 0f, 0, 0, 2, 0));
        w.minIcon.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) {
                w.minimized = !w.minimized;
                w.sv.setVisibility(w.minimized ? View.GONE : View.VISIBLE);
                w.minIcon.setType(w.minimized ? Icons.PLUS : Icons.MINUS);
            }
        });

        Icons.IconView close = new Icons.IconView(Kit.act, Icons.CLOSE, Kit.SUB, 0);
        close.setPadding(Kit.px(6), Kit.px(6), Kit.px(6), Kit.px(6));
        bar.addView(close, Kit.lp(Kit.px(30), Kit.px(30), 0f));
        close.setOnClickListener(new View.OnClickListener() {
            @Override public void onClick(View v) { closeWin(title); }
        });

        // Basliktan surukle
        bar.setOnTouchListener(new View.OnTouchListener() {
            float dx, dy;
            @Override public boolean onTouch(View v, MotionEvent e) {
                switch (e.getActionMasked()) {
                    case MotionEvent.ACTION_DOWN:
                        dx = w.frame.getX() - e.getRawX();
                        dy = w.frame.getY() - e.getRawY();
                        return true;
                    case MotionEvent.ACTION_MOVE:
                        float nx = Math.max(0, Math.min(layer.getWidth() - w.frame.getWidth(), e.getRawX() + dx));
                        float ny = Math.max(0, Math.min(layer.getHeight() - bar0(w), e.getRawY() + dy));
                        w.frame.setX(nx);
                        w.frame.setY(ny);
                        return true;
                    default:
                        return true;
                }
            }
        });

        DisplayMetrics dm = Kit.act.getResources().getDisplayMetrics();
        w.sv = new Widgets.MaxHeightScrollView(Kit.act);
        w.sv.maxH = (int) (dm.heightPixels * 0.62f);
        w.body = new LinearLayout(Kit.act);
        w.body.setOrientation(LinearLayout.VERTICAL);
        w.body.setPadding(Kit.px(12), Kit.px(8), Kit.px(12), Kit.px(12));
        w.sv.addView(w.body);

        box.addView(bar, new LinearLayout.LayoutParams(Kit.MATCH, Kit.WRAP));
        box.addView(w.sv, new LinearLayout.LayoutParams(Kit.MATCH, Kit.WRAP));
        w.frame.addView(box, new FrameLayout.LayoutParams(Kit.px(300), Kit.WRAP));
        layer.addView(w.frame, new FrameLayout.LayoutParams(Kit.WRAP, Kit.WRAP));
        w.frame.setX(Kit.px(70) + (created % 6) * Kit.px(26));
        w.frame.setY(Kit.px(50) + (created % 6) * Kit.px(26));
        created++;
        return w;
    }

    /** Pencerenin en az baslik kismi ekranda kalsin diye sinir. */
    private static int bar0(Win w) {
        return Kit.px(44);
    }

    // ------------------------------------------------------------ icerik

    private static void update(Win w, ArrayList<String[]> lines) {
        StringBuilder sb = new StringBuilder();
        for (String[] p : lines) {
            char t = p[0].charAt(0);
            sb.append(t);
            if ((t == 'C' || t == 'B' || t == 'S') && p.length > 1) sb.append(p[1]);
            sb.append(';');
        }
        String sig = sb.toString();
        if (!sig.equals(w.sig)) {
            w.sig = sig;
            w.body.removeAllViews();
            w.items.clear();
            w.joinNext = false;
            for (String[] p : lines) build(w, p);
        }
        for (int i = 0; i < lines.size() && i < w.items.size(); i++) {
            refresh(w.items.get(i), lines.get(i));
        }
    }

    private static String arg(String[] p, int i) {
        return i < p.length ? p[i] : "";
    }

    private static float num(String s, float def) {
        try {
            return Float.parseFloat(s);
        } catch (Exception e) {
            return def;
        }
    }

    private static void build(Win w, String[] p) {
        final Item it = new Item();
        it.type = p[0].charAt(0);
        it.id = arg(p, 1);
        switch (it.type) {
            case 'T': {
                TextView t = Kit.text("", 13, Kit.TEXT, false);
                it.label = t;
                place(w, t, Kit.lpm(Kit.MATCH, Kit.WRAP, 0f, 0, 4, 0, 4));
                break;
            }
            case 'H': {
                TextView t = Kit.text("", 11, Kit.accent, true);
                t.setLetterSpacing(0.12f);
                it.label = t;
                place(w, t, Kit.lpm(Kit.MATCH, Kit.WRAP, 0f, 0, 12, 0, 4));
                break;
            }
            case 'L': {
                View v = new View(Kit.act);
                v.setBackgroundColor(Kit.LINE);
                place(w, v, Kit.lpm(Kit.MATCH, 1, 0f, 0, 10, 0, 6));
                break;
            }
            case 'C': {
                LinearLayout row = new LinearLayout(Kit.act);
                row.setOrientation(LinearLayout.HORIZONTAL);
                row.setGravity(Gravity.CENTER_VERTICAL);
                row.setPadding(0, Kit.px(5), 0, Kit.px(5));
                final Widgets.CheckBoxView cb = new Widgets.CheckBoxView(Kit.act);
                row.addView(cb, Kit.lp(Kit.px(22), Kit.px(22), 0f));
                TextView t = Kit.text("", 13, Kit.TEXT, false);
                it.label = t;
                row.addView(t, Kit.lpm(0, Kit.WRAP, 1f, 10, 0, 0, 0));
                it.view = cb;
                row.setOnClickListener(new View.OnClickListener() {
                    @Override public void onClick(View v) {
                        boolean nv = !cb.on;
                        cb.setOn(nv);
                        Native.uiEvent("check", it.id, nv ? "1" : "0");
                    }
                });
                place(w, row, new LinearLayout.LayoutParams(Kit.MATCH, Kit.WRAP));
                break;
            }
            case 'B': {
                final TextView b = Kit.pill("", Kit.CARD2, Kit.TEXT, null);
                b.setTextSize(13);
                b.setGravity(Gravity.CENTER);
                b.setOnTouchListener(new View.OnTouchListener() {
                    boolean down;
                    @Override public boolean onTouch(View v, MotionEvent e) {
                        switch (e.getActionMasked()) {
                            case MotionEvent.ACTION_DOWN:
                                down = true;
                                v.setAlpha(0.65f);
                                Native.uiEvent("down", it.id, "");
                                return true;
                            case MotionEvent.ACTION_UP: {
                                v.setAlpha(1f);
                                boolean inside = e.getX() >= 0 && e.getX() <= v.getWidth()
                                        && e.getY() >= 0 && e.getY() <= v.getHeight();
                                Native.uiEvent("up", it.id, "");
                                if (down && inside) Native.uiEvent("click", it.id, "");
                                down = false;
                                return true;
                            }
                            case MotionEvent.ACTION_CANCEL:
                                v.setAlpha(1f);
                                Native.uiEvent("up", it.id, "");
                                down = false;
                                return true;
                            default:
                                return true;
                        }
                    }
                });
                it.label = b;
                place(w, b, Kit.lpm(Kit.MATCH, Kit.WRAP, 0f, 0, 4, 0, 4));
                break;
            }
            case 'J':
                w.joinNext = true;
                break;
            case 'S': {
                LinearLayout col = new LinearLayout(Kit.act);
                col.setOrientation(LinearLayout.VERTICAL);
                TextView t = Kit.text("", 12, Kit.SUB, false);
                it.label = t;
                col.addView(t);
                final Widgets.SliderView sl = new Widgets.SliderView(Kit.act);
                sl.listener = new Widgets.SliderView.Listener() {
                    float last = Float.NaN;
                    @Override public void onChange(float value, boolean done) {
                        float span = sl.max - sl.min;
                        if (done || Float.isNaN(last) || Math.abs(value - last) > span * 0.004f) {
                            last = value;
                            Native.uiEvent("slider", it.id, Float.toString(value));
                        }
                    }
                };
                it.view = sl;
                col.addView(sl, new LinearLayout.LayoutParams(Kit.MATCH, Kit.px(30)));
                place(w, col, Kit.lpm(Kit.MATCH, Kit.WRAP, 0f, 0, 4, 0, 4));
                break;
            }
            default:
                break;
        }
        w.items.add(it);
    }

    /** Bilesenleri govdeye ekler; ui_same_line sonrasi onceki bilesenle ayni satira koyar. */
    private static void place(Win w, View v, LinearLayout.LayoutParams lp) {
        if (w.joinNext && w.body.getChildCount() > 0) {
            w.joinNext = false;
            View last = w.body.getChildAt(w.body.getChildCount() - 1);
            LinearLayout row;
            if (last instanceof LinearLayout && "row".equals(last.getTag())) {
                row = (LinearLayout) last;
            } else {
                w.body.removeView(last);
                row = new LinearLayout(Kit.act);
                row.setOrientation(LinearLayout.HORIZONTAL);
                row.setTag("row");
                LinearLayout.LayoutParams rp = new LinearLayout.LayoutParams(Kit.MATCH, Kit.WRAP);
                rp.topMargin = Kit.px(4);
                rp.bottomMargin = Kit.px(4);
                w.body.addView(row, rp);
                row.addView(last, new LinearLayout.LayoutParams(0, Kit.WRAP, 1f));
            }
            LinearLayout.LayoutParams p2 = new LinearLayout.LayoutParams(0, Kit.WRAP, 1f);
            p2.leftMargin = Kit.px(6);
            row.addView(v, p2);
            return;
        }
        w.body.addView(v, lp);
    }

    private static void setText(TextView t, String s) {
        if (t != null && !t.getText().toString().equals(s)) t.setText(s);
    }

    private static void refresh(Item it, String[] p) {
        switch (it.type) {
            case 'T':
            case 'H':
                setText(it.label, arg(p, 1));
                break;
            case 'C':
                setText(it.label, arg(p, 2));
                ((Widgets.CheckBoxView) it.view).setOn("1".equals(arg(p, 3)));
                break;
            case 'B':
                setText(it.label, arg(p, 2));
                break;
            case 'S': {
                setText(it.label, arg(p, 2));
                Widgets.SliderView sl = (Widgets.SliderView) it.view;
                sl.setRange(num(arg(p, 4), 0f), num(arg(p, 5), 1f));
                if (!sl.dragging) sl.setValue(num(arg(p, 3), 0f));
                break;
            }
            default:
                break;
        }
    }
}
