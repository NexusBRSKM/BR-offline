package com.byreytiz.game.offline;

import android.app.Activity;
import android.app.AlertDialog;
import android.os.Handler;
import android.os.Looper;
import android.view.View;
import android.widget.TextView;

import com.byreytiz.game.R;
import com.nvidia.devtech.NvEventQueueActivity;

import java.util.Locale;

/** Меню паузы (перенесено из «Исхи Русь 2025»). Открывается нажатием на мини-карту. */
public class PauseScreen {
    private final Activity activity;
    private final View root;
    private final TextView timer;
    private final Handler handler = new Handler(Looper.getMainLooper());
    private int seconds;

    private final Runnable tick = new Runnable() {
        @Override
        public void run() {
            seconds++;
            updateTimer();
            handler.postDelayed(this, 1000);
        }
    };

    public PauseScreen(Activity activity) {
        this.activity = activity;
        root = activity.findViewById(R.id.pause_root);
        timer = activity.findViewById(R.id.pause_timer);

        click(R.id.pause_exit, this::confirmExit);
        click(R.id.pause_education, () -> info("Обучение",
                "Нажмите на мини-карту, чтобы открыть паузу.\n"
                        + "Кнопка меню под деньгами открывает планшет: навигатор, транспорт и магазин.\n"
                        + "Команды вводятся в чат, список есть в разделе «Команды»."));
        click(R.id.pause_forum, this::unavailable);
        click(R.id.pause_rules, this::unavailable);
        click(R.id.pause_admin, this::unavailable);
        click(R.id.pause_commands, () -> info("Команды",
                "/menu: открыть паузу\n"
                        + "/veh [400-611]: создать транспорт\n"
                        + "/delveh: убрать транспорт, в котором вы сидите\n"
                        + "/spawn: переместиться на случайную точку спавна\n"
                        + "/pos: показать координаты\n"
                        + "/dl: окно отладки\n"
                        + "/fpsinfo: счётчик FPS\n"
                        + "/hud: настройки клиента"));
        click(R.id.pause_settings, () -> {
            close();
            NvEventQueueActivity.getInstance().showClientSettings();
        });
        click(R.id.pause_map, this::showMap);
        click(R.id.pause_continue, this::close);
        click(R.id.pause_game_menu, () -> {
            hide();
            NvEventQueueActivity.getInstance().openTablet();
        });
    }

    private void click(int id, Runnable action) {
        activity.findViewById(id).setOnClickListener(v -> action.run());
    }

    public boolean isShown() {
        return root.getVisibility() == View.VISIBLE;
    }

    public void show() {
        if (isShown()) return;
        seconds = 0;
        updateTimer();
        handler.postDelayed(tick, 1000);
        root.setVisibility(View.VISIBLE);
        Offline.send(Offline.ACT_FREEZE, 1);
    }

    private void hide() {
        handler.removeCallbacks(tick);
        root.setVisibility(View.GONE);
    }

    public void close() {
        hide();
        Offline.send(Offline.ACT_FREEZE, 0);
    }

    private void updateTimer() {
        timer.setText(String.format(Locale.US, "НА ПАУЗЕ:  %02d:%02d", seconds / 60, seconds % 60));
    }

    /** Навигатор: перемещение между тремя точками спавна. */
    private void showMap() {
        new AlertDialog.Builder(activity)
                .setTitle("Куда переместиться?")
                .setItems(Offline.CITIES, (d, which) -> {
                    close();
                    Offline.send(Offline.ACT_TELEPORT, which);
                })
                .show();
    }

    private void info(String title, String text) {
        new AlertDialog.Builder(activity).setTitle(title).setMessage(text).setPositiveButton("Ок", null).show();
    }

    private void unavailable() {
        Offline.toast(activity, "Недоступно в офлайн-версии");
    }

    private void confirmExit() {
        new AlertDialog.Builder(activity)
                .setMessage("Выйти из игры?")
                .setPositiveButton("Да", (d, w) -> exitGame(activity))
                .setNegativeButton("Нет", null)
                .show();
    }

    public static void exitGame(Activity activity) {
        activity.finishAffinity();
        android.os.Process.killProcess(android.os.Process.myPid());
    }
}
