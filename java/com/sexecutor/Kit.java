package com.sexecutor;

import android.app.Activity;
import android.graphics.Typeface;
import android.graphics.drawable.GradientDrawable;
import android.text.InputType;
import android.util.TypedValue;
import android.view.Gravity;
import android.view.View;
import android.view.inputmethod.EditorInfo;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Toast;

/** Ortak tema degerleri ve gorunum yardimcilari. */
final class Kit {
    static Activity act;
    static float dp = 1f;
    static int accent = 0xFF2B9BFF;

    static final int BAR = 0xFF14161F;
    static final int CARD = 0xF21E2130;
    static final int CARD2 = 0xFF2F3347;
    static final int INPUT = 0xFF171A27;
    static final int TEXT = 0xFFF2F3F8;
    static final int SUB = 0xFF8C90A8;
    static final int DANGER = 0xFFE5484D;
    static final int LINE = 0x33FFFFFF;

    static final int MATCH = -1;
    static final int WRAP = -2;

    static int px(float v) {
        return (int) (v * dp + 0.5f);
    }

    static GradientDrawable round(int color, float rDp, int strokeColor, float strokeDp) {
        GradientDrawable g = new GradientDrawable();
        g.setColor(color);
        g.setCornerRadius(rDp * dp);
        if (strokeDp > 0) g.setStroke(Math.max(1, px(strokeDp)), strokeColor);
        return g;
    }

    static TextView text(String s, float sp, int color, boolean bold) {
        TextView t = new TextView(act);
        t.setText(s);
        t.setTextSize(TypedValue.COMPLEX_UNIT_SP, sp);
        t.setTextColor(color);
        if (bold) t.setTypeface(Typeface.DEFAULT_BOLD);
        return t;
    }

    /** Dugme gibi gorunen TextView. */
    static TextView pill(String label, int bg, int fg, View.OnClickListener l) {
        TextView b = text(label, 13, fg, true);
        b.setGravity(Gravity.CENTER);
        b.setPadding(px(16), px(10), px(16), px(10));
        b.setBackground(round(bg, 12, 0, 0));
        if (l != null) b.setOnClickListener(l);
        return b;
    }

    /** Delta tarzi cerceveli dugme. */
    static TextView outlined(String label, int strokeColor, View.OnClickListener l) {
        TextView b = text(label, 14, TEXT, true);
        b.setGravity(Gravity.CENTER);
        b.setPadding(px(14), px(12), px(14), px(12));
        b.setBackground(round(0xFF171A27, 14, strokeColor, 2));
        if (l != null) b.setOnClickListener(l);
        return b;
    }

    static EditText edit(String hint, boolean multi) {
        EditText e = new EditText(act);
        e.setHint(hint);
        e.setHintTextColor(SUB);
        e.setTextColor(TEXT);
        e.setTypeface(multi ? Typeface.MONOSPACE : Typeface.DEFAULT);
        e.setTextSize(TypedValue.COMPLEX_UNIT_SP, multi ? 14 : 15);
        e.setBackground(round(INPUT, 12, LINE, 1));
        int p = px(12);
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

    static void toast(String s) {
        Toast.makeText(act, s, Toast.LENGTH_SHORT).show();
    }

    static LinearLayout.LayoutParams lp(int w, int h, float weight) {
        return new LinearLayout.LayoutParams(w, h, weight);
    }

    /** Kenar bosluklari dp cinsinden. */
    static LinearLayout.LayoutParams lpm(int w, int h, float weight, int l, int t, int r, int b) {
        LinearLayout.LayoutParams p = new LinearLayout.LayoutParams(w, h, weight);
        p.setMargins(px(l), px(t), px(r), px(b));
        return p;
    }
}
