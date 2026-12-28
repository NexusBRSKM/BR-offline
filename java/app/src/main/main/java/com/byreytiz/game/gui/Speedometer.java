package com.byreytiz.game.gui;

import android.app.Activity;
import android.graphics.PorterDuff;
import android.view.View;
import android.widget.ImageView;
import android.widget.ProgressBar;
import android.widget.TextView;

import com.byreytiz.game.R;
import com.byreytiz.game.gui.util.SpeedometerView;
import com.byreytiz.game.offline.Offline;

/** Спидометр из huracan. */
public class Speedometer {
    // eSpeedoButton в offline/COfflineGame.h
    private static final int BUTTON_ENGINE = 0;
    private static final int BUTTON_LIGHT = 1;
    private static final int BUTTON_TURN_LEFT = 2;
    private static final int BUTTON_TURN_RIGHT = 3;
    private static final int BUTTON_EMERGENCY = 4;
    private static final int BUTTON_DOOR = 5;

    private static final int MAX_HEALTH = 1000;

    private final View root;
    private final SpeedometerView speed;
    private final ProgressBar healthProgress, fuelProgress;
    private final TextView healthText, fuelText;
    private final ImageView lights, lightsIcon, engineIcon, doorIcon, leftTurn, rightTurn, emergency;

    public Speedometer(Activity activity) {
        root = activity.findViewById(R.id.speedometer_main_layout);
        speed = root.findViewById(R.id.speed);
        healthProgress = root.findViewById(R.id.healthProgress);
        healthText = root.findViewById(R.id.healthText);
        fuelProgress = root.findViewById(R.id.fuelProgress);
        fuelText = root.findViewById(R.id.fuelText);
        lights = root.findViewById(R.id.lights);
        lightsIcon = root.findViewById(R.id.lightsIcon);
        engineIcon = root.findViewById(R.id.engineIcon);
        doorIcon = root.findViewById(R.id.doorIcon);
        leftTurn = root.findViewById(R.id.leftTurnLight);
        rightTurn = root.findViewById(R.id.rightTurnLight);
        emergency = root.findViewById(R.id.emergency);
        healthProgress.setMax(MAX_HEALTH);

        button(leftTurn, BUTTON_TURN_LEFT);
        button(rightTurn, BUTTON_TURN_RIGHT);
        button(emergency, BUTTON_EMERGENCY);
        button(lights, BUTTON_LIGHT);
        button(root.findViewById(R.id.speedLayout), BUTTON_ENGINE);
        button(doorIcon, BUTTON_DOOR);
    }

    private void button(View view, int id) {
        view.setOnClickListener(v -> Offline.send(Offline.ACT_SPEEDO_CLICK, id));
    }

    private static void tint(ImageView view, boolean on, int color) {
        if (on) view.setColorFilter(color, PorterDuff.Mode.SRC_IN);
        else view.clearColorFilter();
    }

    /** turn: 0 выкл, 1 левый, 2 правый, 3 аварийка */
    public void UpdateSpeedInfo(int currentSpeed, int fuel, int hp, int mileage, int engine, int light, int turn, int lock) {
        speed.setCurrentSpeed(currentSpeed);

        healthProgress.setProgress(hp);
        healthText.setText(Math.max(0, hp * 100 / MAX_HEALTH) + "%");
        fuelProgress.setProgress(fuel);
        fuelText.setText(fuel + " Л");

        tint(lights, light != 0, 0xFFFBEF6F);
        tint(lightsIcon, light != 0, 0xFFFBEF6F);
        tint(engineIcon, engine != 0, 0xFFB9FF55);
        tint(doorIcon, lock != 0, 0xFFFBDB6F);
        tint(leftTurn, turn == 1, 0xFFFBDB6F);
        tint(rightTurn, turn == 2, 0xFFFBDB6F);
        tint(emergency, turn == 3, 0xFFFF4646);
    }

    public void ShowSpeed() {
        root.setVisibility(View.VISIBLE);
    }

    public void HideSpeed() {
        root.setVisibility(View.GONE);
    }
}
