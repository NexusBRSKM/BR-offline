package com.byreytiz.game.offline;

import android.app.Activity;
import android.app.AlertDialog;
import android.view.View;
import android.view.animation.AnimationUtils;

import com.byreytiz.game.R;
import com.nvidia.devtech.NvEventQueueActivity;

/** Планшет: открывается кнопкой hud_menu. */
public class TabletScreen {
    // стандартные модели GTA SA; в кэше под этими ID могут быть свои машины
    private static final String[] CARS = {"Управлять текущей машиной", "Убрать машину",
            "Infernus (411)", "Sentinel (405)", "Sultan (560)", "Elegy (562)", "Sanchez (468)", "NRG-500 (522)"};
    private static final int[] CAR_MODELS = {0, 0, 411, 405, 560, 562, 468, 522};

    private final Activity activity;
    private final View root;

    public TabletScreen(Activity activity) {
        this.activity = activity;
        root = activity.findViewById(R.id.tablet_root);
        // нажатие мимо планшета и полоска внизу закрывают его
        root.setOnClickListener(v -> close());
        activity.findViewById(R.id.tablet_close).setOnClickListener(v -> close());

        app(R.id.tablet_phone, () -> Offline.toast(activity, "В офлайне звонить некому"));
        app(R.id.tablet_sms, () -> Offline.toast(activity, "Новых сообщений нет"));
        app(R.id.tablet_quests, () -> Offline.toast(activity, "Заданий пока нет"));
        app(R.id.tablet_gps, this::navigator);
        app(R.id.tablet_cars, this::cars);
        app(R.id.tablet_settings, () -> {
            close();
            NvEventQueueActivity.getInstance().showClientSettings();
        });
        app(R.id.tablet_shop, () -> {
            // заморозку снимет сам донат при закрытии
            root.setVisibility(View.GONE);
            NvEventQueueActivity.getInstance().showDonate(Offline.getMoney(activity), Offline.getBc(activity));
        });
    }

    private void app(int id, Runnable action) {
        activity.findViewById(id).setOnClickListener(v -> {
            v.startAnimation(AnimationUtils.loadAnimation(activity, R.anim.button_click));
            action.run();
        });
    }

    public boolean isShown() {
        return root.getVisibility() == View.VISIBLE;
    }

    public void show() {
        if (isShown()) return;
        root.setAlpha(0f);
        root.setVisibility(View.VISIBLE);
        root.animate().alpha(1f).setDuration(200).start();
        Offline.send(Offline.ACT_FREEZE, 1);
    }

    public void close() {
        if (!isShown()) return;
        root.setVisibility(View.GONE);
        Offline.send(Offline.ACT_FREEZE, 0);
    }

    private void navigator() {
        new AlertDialog.Builder(activity)
                .setTitle("Куда переместиться?")
                .setItems(Offline.CITIES, (d, which) -> {
                    close();
                    Offline.send(Offline.ACT_TELEPORT, which);
                })
                .show();
    }

    private void cars() {
        new AlertDialog.Builder(activity)
                .setTitle("Автомобили")
                .setItems(CARS, (d, which) -> {
                    close();
                    if (which == 0) Offline.send(Offline.ACT_OPEN_RADIAL, 0);
                    else if (which == 1) Offline.send(Offline.ACT_DELETE_VEHICLE, 0);
                    else Offline.send(Offline.ACT_SPAWN_VEHICLE, CAR_MODELS[which]);
                })
                .show();
    }
}
