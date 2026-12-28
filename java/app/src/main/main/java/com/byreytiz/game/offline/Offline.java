package com.byreytiz.game.offline;

import android.content.Context;
import android.content.SharedPreferences;
import android.os.Environment;
import android.widget.Toast;

import com.nvidia.devtech.NvEventQueueActivity;

import org.ini4j.Wini;

import java.io.File;

/** Общие данные офлайн-режима: действия для C++, персонаж и кошелёк доната. */
public final class Offline {
    // держать в синхроне с eOfflineAction в cpp: offline/COfflineGame.h
    public static final int ACT_PREVIEW_SKIN = 1;
    public static final int ACT_START_GAME = 2;
    public static final int ACT_OPEN_CREATION = 3;
    public static final int ACT_CANCEL_CREATION = 4;
    public static final int ACT_FREEZE = 5;
    public static final int ACT_SPAWN_VEHICLE = 6;
    public static final int ACT_DELETE_VEHICLE = 7;
    public static final int ACT_TELEPORT = 8;
    public static final int ACT_SET_MONEY = 9;
    public static final int ACT_SPEEDO_CLICK = 10;
    public static final int ACT_OPEN_RADIAL = 11;

    public static final int DEFAULT_SKIN = 79;
    // порядок как в COfflineGame.cpp
    public static final String[] CITIES = {"БАТЫРЕВО", "АРЗАМАС", "ЮЖКА"};

    private Offline() {
    }

    public static void send(int action, int arg) {
        NvEventQueueActivity game = NvEventQueueActivity.getInstance();
        if (game != null) game.offlineAction(action, arg);
    }

    public static void toast(Context context, String text) {
        Toast.makeText(context, text, Toast.LENGTH_SHORT).show();
    }

    private static SharedPreferences prefs(Context context) {
        return context.getSharedPreferences("offline", Context.MODE_PRIVATE);
    }

    public static boolean hasCharacter(Context context) {
        return prefs(context).contains("skin");
    }

    public static int getSkin(Context context) {
        return prefs(context).getInt("skin", DEFAULT_SKIN);
    }

    public static boolean isFemale(Context context) {
        return prefs(context).getBoolean("female", false);
    }

    public static String getName(Context context) {
        return prefs(context).getString("name", "");
    }

    public static String getSurname(Context context) {
        return prefs(context).getString("surname", "");
    }

    public static void saveCharacter(Context context, String name, String surname, boolean female, int skin) {
        prefs(context).edit()
                .putString("name", name)
                .putString("surname", surname)
                .putBoolean("female", female)
                .putInt("skin", skin)
                .apply();

        // ник для чата: клиент читает его из settings.ini при запуске
        try {
            File file = new File(Environment.getExternalStorageDirectory() + "/Reytiz/SAMP/settings.ini");
            if (file.exists()) {
                Wini ini = new Wini(file);
                ini.put("client", "name", name + "_" + surname);
                ini.store();
            }
        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    public static int getMoney(Context context) {
        return prefs(context).getInt("money", 0);
    }

    public static int getBc(Context context) {
        return prefs(context).getInt("bc", 0);
    }

    public static void setWallet(Context context, int money, int bc) {
        saveWallet(context, money, bc);
        send(ACT_SET_MONEY, money);
    }

    /** без обращения к игре: для главного меню */
    public static void saveWallet(Context context, int money, int bc) {
        prefs(context).edit().putInt("money", money).putInt("bc", bc).apply();
    }

    public static void resetCharacter(Context context) {
        prefs(context).edit().remove("skin").apply();
    }

    /** «Магазин» из главного меню: открыть донат, когда игра загрузится */
    public static void requestShop(Context context, boolean open) {
        prefs(context).edit().putBoolean("open_shop", open).apply();
    }

    public static boolean consumeShopRequest(Context context) {
        boolean requested = prefs(context).getBoolean("open_shop", false);
        if (requested) requestShop(context, false);
        return requested;
    }

    /** true, если промокод принят впервые */
    public static boolean redeemPromo(Context context, String code) {
        if (!"START".equalsIgnoreCase(code.trim()) || prefs(context).getBoolean("promo_used", false)) {
            return false;
        }
        prefs(context).edit().putBoolean("promo_used", true).apply();
        setWallet(context, getMoney(context), getBc(context) + 500);
        return true;
    }
}
