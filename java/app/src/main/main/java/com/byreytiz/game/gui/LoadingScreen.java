package com.byreytiz.game.gui;

import android.app.Activity;
import android.view.View;
import android.widget.TextView;

import com.akexorcist.roundcornerprogressbar.RoundCornerProgressBar;
import com.byreytiz.game.R;
import com.byreytiz.game.gui.util.Utils;

/** Экран загрузки игры (раньше здесь же был выбор сервера). */
public class LoadingScreen {
    private final View root;
    private final TextView percentText;
    private final RoundCornerProgressBar progressbar;

    public LoadingScreen(Activity activity) {
        root = activity.findViewById(R.id.br_serverselect_layout);
        percentText = activity.findViewById(R.id.loading_percent);
        progressbar = activity.findViewById(R.id.progress_bar);
    }

    public void Update(int percent) {
        if (percent <= 100) {
            percentText.setText(percent + "%");
            progressbar.setProgress(percent);
        } else {
            Utils.HideLayout(root, true);
        }
    }

    public void Show() {
        Utils.ShowLayout(root, false);
    }
}
