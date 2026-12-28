package com.byreytiz.game.offline;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.view.LayoutInflater;
import android.view.View;
import android.view.inputmethod.InputMethodManager;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;

import com.byreytiz.game.R;
import com.byreytiz.game.gui.keyboard.KeyBoard;
import com.byreytiz.game.gui.keyboard.KeyboardEditText;
import com.nvidia.devtech.NvEventQueueActivity;

import java.util.Random;

/** Экран создания персонажа (перенесён из copymatrp, переделан под офлайн). */
public class CreationScreen {
    private static final int[] MALE_SKINS = {Offline.DEFAULT_SKIN, 98, 97, 35, 71};
    private static final int[] FEMALE_SKINS = {40, 63};

    private static final String[] MALE_NAMES = {"Ivan", "Artem", "Maxim", "Nikita", "Roman", "Denis"};
    private static final String[] FEMALE_NAMES = {"Anna", "Maria", "Alina", "Daria", "Sofia", "Vera"};
    private static final String[] SURNAMES = {"Volkov", "Orlov", "Sokolov", "Morozov", "Lebedev", "Zaytsev"};

    private final Activity activity;
    private final View root, back;
    private final TextView male, female, city;
    private final LinearLayout cards;
    private final KeyboardEditText name, surname, promo;

    private boolean isFemale;
    private boolean canCancel;
    private int skin = Offline.DEFAULT_SKIN;

    public CreationScreen(Activity activity) {
        this.activity = activity;
        root = activity.findViewById(R.id.creation_root);
        back = activity.findViewById(R.id.creation_back);
        male = activity.findViewById(R.id.creation_male);
        female = activity.findViewById(R.id.creation_female);
        city = activity.findViewById(R.id.creation_city);
        cards = activity.findViewById(R.id.creation_cards);
        name = activity.findViewById(R.id.creation_name);
        surname = activity.findViewById(R.id.creation_surname);
        promo = activity.findViewById(R.id.creation_promo);

        male.setOnClickListener(v -> setGender(false));
        female.setOnClickListener(v -> setGender(true));
        activity.findViewById(R.id.creation_random).setOnClickListener(v -> randomName());
        activity.findViewById(R.id.creation_continue).setOnClickListener(v -> confirm());
        back.setOnClickListener(v -> back());
        bindKeyboardField(name);
        bindKeyboardField(surname);
        bindKeyboardField(promo);
    }

    private void bindKeyboardField(KeyboardEditText field) {
        field.setShowSoftInputOnFocus(false);
        field.setOnTouchListener((v, event) -> {
            if (event.getAction() == android.view.MotionEvent.ACTION_UP) {
                field.requestFocus();
                KeyBoard.getKeyBoard().OpenKeyBoard(field);
                field.setSelection(field.getText().length());
            }
            return true;
        });
    }

    public void show(boolean canCancel, int spawnIndex) {
        this.canCancel = canCancel;
        isFemale = Offline.isFemale(activity);
        skin = Offline.getSkin(activity);
        name.setText(Offline.getName(activity));
        surname.setText(Offline.getSurname(activity));
        promo.setText("");
        // при смене имени из доната город не показываем
        boolean showCity = spawnIndex >= 0;
        city.setText(showCity ? Offline.CITIES[spawnIndex] : "");
        city.setVisibility(showCity ? View.VISIBLE : View.GONE);
        activity.findViewById(R.id.creation_city_label).setVisibility(showCity ? View.VISIBLE : View.GONE);
        root.setVisibility(View.VISIBLE);
        ((NvEventQueueActivity) activity).setChatVisible(false);
        updateGenderButtons();
        buildCards();
        Offline.send(Offline.ACT_OPEN_CREATION, 0);
        Offline.send(Offline.ACT_PREVIEW_SKIN, skin);
    }

    private void setGender(boolean female) {
        if (isFemale == female) return;
        isFemale = female;
        skin = female ? FEMALE_SKINS[0] : MALE_SKINS[0];
        updateGenderButtons();
        buildCards();
        Offline.send(Offline.ACT_PREVIEW_SKIN, skin);
    }

    private void updateGenderButtons() {
        male.setSelected(!isFemale);
        female.setSelected(isFemale);
    }

    private void buildCards() {
        cards.removeAllViews();
        LayoutInflater inflater = LayoutInflater.from(activity);
        for (int id : isFemale ? FEMALE_SKINS : MALE_SKINS) {
            View card = inflater.inflate(R.layout.offline_skin_card, cards, false);
            int image = activity.getResources().getIdentifier("skin_preview_" + id, "drawable",
                    activity.getResources().getResourcePackageName(R.drawable.skin_preview_79));
            ((ImageView) card.findViewById(R.id.skin_card_image)).setImageResource(image);
            card.setSelected(id == skin);
            card.setTag(id);
            card.setOnClickListener(v -> {
                skin = (Integer) v.getTag();
                for (int i = 0; i < cards.getChildCount(); i++) {
                    cards.getChildAt(i).setSelected(cards.getChildAt(i) == v);
                }
                Offline.send(Offline.ACT_PREVIEW_SKIN, skin);
            });
            cards.addView(card);
        }
    }

    private void randomName() {
        Random random = new Random();
        String[] names = isFemale ? FEMALE_NAMES : MALE_NAMES;
        name.setText(names[random.nextInt(names.length)]);
        surname.setText(SURNAMES[random.nextInt(SURNAMES.length)] + (isFemale ? "a" : ""));
    }

    private void confirm() {
        String first = name.getText().toString().trim();
        String last = surname.getText().toString().trim();
        // ник SA-MP: только латиница, вместе с "_" не длиннее 24 символов
        if (!first.matches("[A-Za-z]{2,11}") || !last.matches("[A-Za-z]{2,12}")) {
            Offline.toast(activity, "Имя и фамилия: латиницей, от 2 до 11 букв");
            return;
        }

        String code = promo.getText().toString();
        if (!code.trim().isEmpty()) {
            Offline.toast(activity, Offline.redeemPromo(activity, code)
                    ? "Промокод принят: +500 BC" : "Промокод не найден или уже использован");
        }

        Offline.saveCharacter(activity, first, last, isFemale, skin);
        hide();
        Offline.send(Offline.ACT_START_GAME, skin);
        ((NvEventQueueActivity) activity).openPendingShop();
    }

    private void back() {
        if (canCancel) {
            hide();
            Offline.send(Offline.ACT_CANCEL_CREATION, 0);
            return;
        }
        new AlertDialog.Builder(activity)
                .setMessage("Выйти из игры?")
                .setPositiveButton("Да", (d, w) -> PauseScreen.exitGame(activity))
                .setNegativeButton("Нет", null)
                .show();
    }

    private void hide() {
        InputMethodManager keyboard = (InputMethodManager) activity.getSystemService(Context.INPUT_METHOD_SERVICE);
        keyboard.hideSoftInputFromWindow(root.getWindowToken(), 0);
        KeyBoard keyBoard = KeyBoard.getKeyBoard();
        if (keyBoard != null && keyBoard.isShown()) {
            keyBoard.q();
        }
        root.setVisibility(View.GONE);
        ((NvEventQueueActivity) activity).setChatVisible(true);
    }
}
