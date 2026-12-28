package com.byreytiz.game.gui.keyboard;

import android.content.Context;
import android.os.Build;
import android.util.AttributeSet;
import android.view.KeyEvent;
import android.widget.EditText;

import java.util.ArrayList;

/** Поле ввода внутриигровой клавиатуры: системную клавиатуру не показывает. */
@SuppressWarnings("AppCompatCustomView")
public class KeyboardEditText extends EditText {
    public interface c {
    }

    private c backListener;
    public final ArrayList<OnFocusChangeListener> c = new ArrayList<>();

    public KeyboardEditText(Context context, AttributeSet attrs) {
        super(context, attrs);
        setOnFocusChangeListener((view, focused) -> {
            for (int i = 0; i < c.size(); i++) c.get(i).onFocusChange(view, focused);
        });
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.LOLLIPOP) setShowSoftInputOnFocus(false);
    }

    public final void a(OnFocusChangeListener listener) {
        c.remove(listener);
    }

    @Override
    public boolean onKeyPreIme(int keyCode, KeyEvent event) {
        if (keyCode != KeyEvent.KEYCODE_BACK || backListener == null) return false;
        KeyBoard.getKeyBoard().q();
        return true;
    }

    public void setOnBackListener(c listener) {
        backListener = listener;
    }
}
