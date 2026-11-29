package com.sexecutor;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.graphics.RectF;
import android.view.View;

/** Emoji yok: tum ikonlar Canvas ile cizilir. */
final class Icons {
    static final int HOME = 0, GAMEPAD = 1, BOLT = 2, TERMINAL = 3, GEAR = 4, EXIT = 5,
            SEARCH = 6, CLOSE = 7, PLUS = 8, MINUS = 9, DOTS = 10, CAR = 11, FOLDER = 12;

    static final class IconView extends View {
        int type;
        int color;
        int hole;   // "oyuk" detaylarin rengi (ikonun durdugu zeminle ayni)
        private final Paint fill = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Paint line = new Paint(Paint.ANTI_ALIAS_FLAG);
        private final Path path = new Path();
        private final RectF rect = new RectF();

        IconView(Context ctx, int type, int color, int hole) {
            super(ctx);
            this.type = type;
            this.color = color;
            this.hole = hole;
            fill.setStyle(Paint.Style.FILL);
            line.setStyle(Paint.Style.STROKE);
            line.setStrokeCap(Paint.Cap.ROUND);
            line.setStrokeJoin(Paint.Join.ROUND);
        }

        void setType(int t) {
            type = t;
            invalidate();
        }

        void setColors(int color, int hole) {
            this.color = color;
            this.hole = hole;
            invalidate();
        }

        @Override
        protected void onDraw(Canvas c) {
            float s = Math.min(getWidth(), getHeight());
            if (s <= 0) return;
            c.save();
            c.translate((getWidth() - s) / 2f, (getHeight() - s) / 2f);
            fill.setColor(color);
            line.setColor(color);
            line.setStrokeWidth(s * 0.09f);
            switch (type) {
                case HOME: home(c, s); break;
                case GAMEPAD: gamepad(c, s); break;
                case BOLT: bolt(c, s); break;
                case TERMINAL: terminal(c, s); break;
                case GEAR: gear(c, s); break;
                case EXIT: exit(c, s); break;
                case SEARCH:
                    c.drawCircle(0.44f * s, 0.44f * s, 0.20f * s, line);
                    c.drawLine(0.59f * s, 0.59f * s, 0.80f * s, 0.80f * s, line);
                    break;
                case CLOSE:
                    c.drawLine(0.26f * s, 0.26f * s, 0.74f * s, 0.74f * s, line);
                    c.drawLine(0.74f * s, 0.26f * s, 0.26f * s, 0.74f * s, line);
                    break;
                case PLUS:
                    c.drawLine(0.50f * s, 0.24f * s, 0.50f * s, 0.76f * s, line);
                    c.drawLine(0.24f * s, 0.50f * s, 0.76f * s, 0.50f * s, line);
                    break;
                case MINUS:
                    c.drawLine(0.25f * s, 0.50f * s, 0.75f * s, 0.50f * s, line);
                    break;
                case DOTS:
                    c.drawCircle(0.5f * s, 0.22f * s, 0.07f * s, fill);
                    c.drawCircle(0.5f * s, 0.50f * s, 0.07f * s, fill);
                    c.drawCircle(0.5f * s, 0.78f * s, 0.07f * s, fill);
                    break;
                case CAR: car(c, s); break;
                case FOLDER: folder(c, s); break;
                default: break;
            }
            c.restore();
        }

        private void car(Canvas c, float s) {
            rect.set(0.08f * s, 0.46f * s, 0.92f * s, 0.72f * s);
            c.drawRoundRect(rect, 0.09f * s, 0.09f * s, fill);
            path.reset();
            path.moveTo(0.24f * s, 0.47f * s);
            path.lineTo(0.36f * s, 0.28f * s);
            path.lineTo(0.64f * s, 0.28f * s);
            path.lineTo(0.78f * s, 0.47f * s);
            path.close();
            c.drawPath(path, fill);
            fill.setColor(hole);
            path.reset();
            path.moveTo(0.32f * s, 0.46f * s);
            path.lineTo(0.40f * s, 0.34f * s);
            path.lineTo(0.62f * s, 0.34f * s);
            path.lineTo(0.70f * s, 0.46f * s);
            path.close();
            c.drawPath(path, fill);
            c.drawCircle(0.29f * s, 0.73f * s, 0.12f * s, fill);
            c.drawCircle(0.71f * s, 0.73f * s, 0.12f * s, fill);
            fill.setColor(color);
            c.drawCircle(0.29f * s, 0.73f * s, 0.08f * s, fill);
            c.drawCircle(0.71f * s, 0.73f * s, 0.08f * s, fill);
        }

        private void folder(Canvas c, float s) {
            path.reset();
            path.moveTo(0.10f * s, 0.26f * s);
            path.lineTo(0.38f * s, 0.26f * s);
            path.lineTo(0.46f * s, 0.36f * s);
            path.lineTo(0.90f * s, 0.36f * s);
            path.lineTo(0.90f * s, 0.78f * s);
            path.lineTo(0.10f * s, 0.78f * s);
            path.close();
            c.drawPath(path, fill);
        }

        private void home(Canvas c, float s) {
            path.reset();
            path.moveTo(0.50f * s, 0.16f * s);
            path.lineTo(0.86f * s, 0.48f * s);
            path.lineTo(0.75f * s, 0.48f * s);
            path.lineTo(0.75f * s, 0.82f * s);
            path.lineTo(0.58f * s, 0.82f * s);
            path.lineTo(0.58f * s, 0.60f * s);
            path.lineTo(0.42f * s, 0.60f * s);
            path.lineTo(0.42f * s, 0.82f * s);
            path.lineTo(0.25f * s, 0.82f * s);
            path.lineTo(0.25f * s, 0.48f * s);
            path.lineTo(0.14f * s, 0.48f * s);
            path.close();
            c.drawPath(path, fill);
        }

        private void gamepad(Canvas c, float s) {
            rect.set(0.10f * s, 0.30f * s, 0.90f * s, 0.74f * s);
            c.drawRoundRect(rect, 0.20f * s, 0.20f * s, fill);
            fill.setColor(hole);
            rect.set(0.22f * s, 0.485f * s, 0.40f * s, 0.545f * s);
            c.drawRect(rect, fill);
            rect.set(0.28f * s, 0.425f * s, 0.34f * s, 0.605f * s);
            c.drawRect(rect, fill);
            c.drawCircle(0.64f * s, 0.46f * s, 0.040f * s, fill);
            c.drawCircle(0.73f * s, 0.55f * s, 0.040f * s, fill);
            fill.setColor(color);
        }

        private void bolt(Canvas c, float s) {
            path.reset();
            path.moveTo(0.58f * s, 0.10f * s);
            path.lineTo(0.26f * s, 0.55f * s);
            path.lineTo(0.47f * s, 0.55f * s);
            path.lineTo(0.40f * s, 0.90f * s);
            path.lineTo(0.76f * s, 0.42f * s);
            path.lineTo(0.55f * s, 0.42f * s);
            path.close();
            c.drawPath(path, fill);
        }

        private void terminal(Canvas c, float s) {
            path.reset();
            path.moveTo(0.22f * s, 0.30f * s);
            path.lineTo(0.46f * s, 0.50f * s);
            path.lineTo(0.22f * s, 0.70f * s);
            c.drawPath(path, line);
            c.drawLine(0.52f * s, 0.74f * s, 0.80f * s, 0.74f * s, line);
        }

        private void gear(Canvas c, float s) {
            for (int i = 0; i < 8; i++) {
                c.save();
                c.rotate(i * 45f, 0.5f * s, 0.5f * s);
                rect.set(0.455f * s, 0.10f * s, 0.545f * s, 0.30f * s);
                c.drawRect(rect, fill);
                c.restore();
            }
            c.drawCircle(0.5f * s, 0.5f * s, 0.28f * s, fill);
            fill.setColor(hole);
            c.drawCircle(0.5f * s, 0.5f * s, 0.12f * s, fill);
            fill.setColor(color);
        }

        private void exit(Canvas c, float s) {
            path.reset();
            path.moveTo(0.46f * s, 0.20f * s);
            path.lineTo(0.22f * s, 0.20f * s);
            path.lineTo(0.22f * s, 0.80f * s);
            path.lineTo(0.46f * s, 0.80f * s);
            c.drawPath(path, line);
            c.drawLine(0.40f * s, 0.50f * s, 0.80f * s, 0.50f * s, line);
            path.reset();
            path.moveTo(0.66f * s, 0.34f * s);
            path.lineTo(0.80f * s, 0.50f * s);
            path.lineTo(0.66f * s, 0.66f * s);
            c.drawPath(path, line);
        }
    }
}
