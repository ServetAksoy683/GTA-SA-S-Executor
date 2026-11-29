package com.sexecutor;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Color;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.view.MotionEvent;
import android.view.View;
import android.widget.ScrollView;

/** Lua pencereleri icin ozel cizilen bilesenler. */
final class Widgets {

    static final class CheckBoxView extends View {
        boolean on;
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Path check = new Path();
        private final RectF r = new RectF();

        CheckBoxView(Context c) {
            super(c);
        }

        void setOn(boolean v) {
            if (on != v) {
                on = v;
                invalidate();
            }
        }

        @Override
        protected void onDraw(Canvas c) {
            float w = getWidth();
            float h = getHeight();
            r.set(w * 0.08f, h * 0.08f, w * 0.92f, h * 0.92f);
            float rad = w * 0.26f;
            p.setStyle(Paint.Style.FILL);
            p.setColor(on ? Kit.accent : Kit.INPUT);
            c.drawRoundRect(r, rad, rad, p);
            p.setStyle(Paint.Style.STROKE);
            if (!on) {
                p.setStrokeWidth(Kit.dp * 1.5f);
                p.setColor(Kit.SUB);
                c.drawRoundRect(r, rad, rad, p);
            } else {
                p.setStrokeWidth(w * 0.11f);
                p.setStrokeCap(Paint.Cap.ROUND);
                p.setStrokeJoin(Paint.Join.ROUND);
                p.setColor(Color.WHITE);
                check.reset();
                check.moveTo(0.27f * w, 0.52f * h);
                check.lineTo(0.43f * w, 0.68f * h);
                check.lineTo(0.74f * w, 0.32f * h);
                c.drawPath(check, p);
            }
        }
    }

    static final class SliderView extends View {
        interface Listener {
            void onChange(float value, boolean done);
        }

        float min = 0f, max = 1f, value = 0f;
        boolean dragging;
        Listener listener;
        private final Paint p = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final RectF r = new RectF();

        SliderView(Context c) {
            super(c);
        }

        void setRange(float mn, float mx) {
            min = mn;
            max = mx > mn ? mx : mn + 1f;
        }

        void setValue(float v) {
            value = Math.max(min, Math.min(max, v));
            invalidate();
        }

        private float frac() {
            return (value - min) / (max - min);
        }

        @Override
        protected void onDraw(Canvas c) {
            float pad = Kit.dp * 10f;
            float w = getWidth() - 2 * pad;
            float cy = getHeight() / 2f;
            float th = Kit.dp * 6f;
            p.setStyle(Paint.Style.FILL);
            p.setColor(Kit.INPUT);
            r.set(pad, cy - th / 2f, pad + w, cy + th / 2f);
            c.drawRoundRect(r, th, th, p);
            p.setColor(Kit.accent);
            r.set(pad, cy - th / 2f, pad + w * frac(), cy + th / 2f);
            c.drawRoundRect(r, th, th, p);
            p.setColor(Color.WHITE);
            c.drawCircle(pad + w * frac(), cy, Kit.dp * 9f, p);
        }

        @Override
        public boolean onTouchEvent(MotionEvent e) {
            switch (e.getActionMasked()) {
                case MotionEvent.ACTION_DOWN:
                    dragging = true;
                    if (getParent() != null) getParent().requestDisallowInterceptTouchEvent(true);
                    update(e.getX(), false);
                    return true;
                case MotionEvent.ACTION_MOVE:
                    update(e.getX(), false);
                    return true;
                case MotionEvent.ACTION_UP:
                case MotionEvent.ACTION_CANCEL:
                    update(e.getX(), true);
                    dragging = false;
                    return true;
                default:
                    return super.onTouchEvent(e);
            }
        }

        private void update(float x, boolean done) {
            float pad = Kit.dp * 10f;
            float t = (x - pad) / Math.max(1f, getWidth() - 2 * pad);
            t = Math.max(0f, Math.min(1f, t));
            value = min + t * (max - min);
            invalidate();
            if (listener != null) listener.onChange(value, done);
        }
    }

    static final class MaxHeightScrollView extends ScrollView {
        int maxH = 0;

        MaxHeightScrollView(Context c) {
            super(c);
        }

        @Override
        protected void onMeasure(int w, int h) {
            if (maxH > 0) h = MeasureSpec.makeMeasureSpec(maxH, MeasureSpec.AT_MOST);
            super.onMeasure(w, h);
        }
    }
}
