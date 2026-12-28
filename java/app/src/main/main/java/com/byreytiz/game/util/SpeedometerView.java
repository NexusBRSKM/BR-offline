package com.byreytiz.game.gui.util;

import android.content.Context;
import android.content.res.TypedArray;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.RectF;
import android.util.AttributeSet;
import android.view.View;

import androidx.core.content.res.ResourcesCompat;

import com.byreytiz.game.R;

/** Полукруглая шкала скорости из huracan (переписана с Kotlin). */
public class SpeedometerView extends View {
    private static final int DIVISIONS = 13;

    private final Paint backgroundArc = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint progressArc = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final Paint text = new Paint(Paint.ANTI_ALIAS_FLAG);
    private final RectF arcBounds = new RectF();

    private float arcWidth = 16f;
    private float centerX, centerY, radius, minorTextSize, majorTextSize;
    private int currentSpeed;
    private int maxSpeed = 240;
    private int step = 240 / (DIVISIONS - 1);

    public SpeedometerView(Context context) {
        this(context, null);
    }

    public SpeedometerView(Context context, AttributeSet attrs) {
        this(context, attrs, 0);
    }

    public SpeedometerView(Context context, AttributeSet attrs, int defStyleAttr) {
        super(context, attrs, defStyleAttr);

        backgroundArc.setColor(0x66FFFFFF);
        backgroundArc.setStyle(Paint.Style.STROKE);
        backgroundArc.setStrokeCap(Paint.Cap.ROUND);
        progressArc.setColor(0xFFFFFFFF);
        progressArc.setStyle(Paint.Style.STROKE);
        progressArc.setStrokeCap(Paint.Cap.ROUND);
        text.setColor(0xFFFFFFFF);
        text.setTextAlign(Paint.Align.CENTER);

        TypedArray a = context.obtainStyledAttributes(attrs, R.styleable.SpeedometerView, defStyleAttr, 0);
        try {
            setCurrentSpeed(a.getInt(R.styleable.SpeedometerView_speed_currentSpeed, 0));
            setMaxSpeed(a.getInt(R.styleable.SpeedometerView_speed_maxSpeed, 240));
            arcWidth = a.getDimension(R.styleable.SpeedometerView_speed_arcWidth, 16f);
            int font = a.getResourceId(R.styleable.SpeedometerView_speed_font, 0);
            if (font != 0 && !isInEditMode()) {
                text.setTypeface(ResourcesCompat.getFont(context, font));
            }
        } finally {
            a.recycle();
        }
        backgroundArc.setStrokeWidth(arcWidth);
        progressArc.setStrokeWidth(arcWidth);
    }

    public void setMaxSpeed(int value) {
        int clamped = Math.max(120, Math.min(value, 500));
        int perDivision = clamped / (DIVISIONS - 1);
        maxSpeed = perDivision % 5 == 0 ? clamped : ((perDivision + 4) / 5) * 5 * (DIVISIONS - 1);
        step = maxSpeed / (DIVISIONS - 1);
        invalidate();
    }

    public void setCurrentSpeed(int value) {
        if (currentSpeed != value) {
            currentSpeed = value;
            invalidate();
        }
    }

    @Override
    protected void onMeasure(int widthSpec, int heightSpec) {
        int width = MeasureSpec.getSize(widthSpec);
        setMeasuredDimension(width, resolveSize(width / 2 + (int) arcWidth, heightSpec));
    }

    @Override
    protected void onSizeChanged(int w, int h, int oldW, int oldH) {
        super.onSizeChanged(w, h, oldW, oldH);
        centerX = w / 2f;
        centerY = w / 2f;
        arcBounds.set(arcWidth, arcWidth, w - arcWidth, w - arcWidth);
        radius = (w - 5f * arcWidth) / 2f;
        minorTextSize = w / 21f;
        majorTextSize = w / 4.3f;
    }

    @Override
    protected void onDraw(Canvas canvas) {
        super.onDraw(canvas);
        canvas.drawArc(arcBounds, 180f, 180f, false, backgroundArc);
        float sweep = Math.max(0, Math.min(currentSpeed, maxSpeed)) * 180f / maxSpeed;
        canvas.drawArc(arcBounds, 180f, sweep, false, progressArc);

        text.setTextSize(minorTextSize);
        float angleStep = 180f / (DIVISIONS - 1);
        for (int i = 0; i < DIVISIONS; i++) {
            int value = step * i;
            double radians = Math.toRadians(180f + i * angleStep);
            float x = centerX + (radius - arcWidth * 3f) * (float) Math.cos(radians);
            float y = centerY + (radius - arcWidth * 3f) * (float) Math.sin(radians);
            text.setColor(value > currentSpeed ? 0x8FFFFFFF : 0xFFFFFFFF);
            canvas.drawText(String.valueOf(value), x, y, text);
        }

        text.setColor(0xFFFFFFFF);
        text.setTextSize(majorTextSize);
        canvas.drawText(String.valueOf(currentSpeed), getWidth() / 2f, getHeight() / 1.55f, text);
    }
}
