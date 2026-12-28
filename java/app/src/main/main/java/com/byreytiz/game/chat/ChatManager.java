package com.byreytiz.game.gui.chat;

import android.app.Activity;
import android.graphics.Color;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import android.widget.TextView;

import androidx.annotation.NonNull;
import androidx.recyclerview.widget.LinearLayoutManager;
import androidx.recyclerview.widget.RecyclerView;

import com.byreytiz.game.R;
import com.byreytiz.game.gui.keyboard.KeyBoard;
import com.byreytiz.game.gui.util.CustomRecyclerView;
import com.byreytiz.game.gui.util.Utils;

import java.util.ArrayList;

/** Java-чат из «Матрешки» (код EDGAR 3.0), переделан под офлайн. */
public class ChatManager {
    private static final int MAX_MESSAGES = 40;
    private static ChatManager instance;

    private final Activity activity;
    private final View root, background;
    private final CustomRecyclerView messages;
    private final ArrayList<String> list = new ArrayList<>();
    private final Adapter adapter = new Adapter();
    private boolean isOpen;

    /** текст в UTF-8; реализация в util/CJavaWrapper.cpp */
    public native void sendChatMessages(byte[] message);

    public ChatManager(Activity activity) {
        instance = this;
        this.activity = activity;
        root = activity.findViewById(R.id.chat);
        background = activity.findViewById(R.id.msg_box);
        messages = activity.findViewById(R.id.msg_messages);

        messages.setLayoutManager(new LinearLayoutManager(activity));
        messages.setAdapter(adapter);
        messages.setVerticalScrollBarEnabled(false);
        messages.setEnableScrolling(false);
        background.setAlpha(0.0f);
        // чат появляется только в игре: setChatVisible(true)
        root.setVisibility(View.GONE);

        // пустой чат не видно и не открыть (открывается тапом по сообщению)
        addMessage("{FFFFFF}Добро пожаловать в {FF3B30}Blood Russian Offline{FFFFFF}!");
        addMessage("{C8C8C8}Нажмите на сообщение, чтобы открыть чат. Команды: {FFFFFF}/help");
    }

    public static ChatManager getChatManager() {
        return instance;
    }

    public void open() {
        if (isOpen) return;
        isOpen = true;
        messages.setVerticalScrollBarEnabled(true);
        messages.setEnableScrolling(true);
        background.animate().alpha(1.0f).setDuration(300).start();
        KeyBoard.getKeyBoard().OpenKeyBoard(null);
    }

    public void close() {
        if (isOpen) KeyBoard.getKeyBoard().q();
    }

    /** вызывается клавиатурой, когда она закрывается */
    public void onKeyboardClosed() {
        if (!isOpen) return;
        isOpen = false;
        messages.setVerticalScrollBarEnabled(false);
        messages.setEnableScrolling(false);
        background.animate().alpha(0.0f).setDuration(300).start();
        if (!list.isEmpty()) messages.scrollToPosition(list.size() - 1);
    }

    public void submitText(String text) {
        if (text == null) return;
        String trimmed = text.trim();
        if (trimmed.isEmpty()) return;

        try {
            sendChatMessages(trimmed.getBytes("UTF-8"));
        } catch (java.io.UnsupportedEncodingException e) {
            throw new AssertionError(e); // UTF-8 есть всегда
        }
    }

    public void setVisible(boolean visible) {
        root.setVisibility(visible ? View.VISIBLE : View.GONE);
    }

    public void addMessage(String message) {
        activity.runOnUiThread(() -> {
            if (list.size() >= MAX_MESSAGES) {
                list.remove(0);
                adapter.notifyItemRemoved(0);
            }
            list.add(message);
            adapter.notifyItemInserted(list.size() - 1);
            if (!isOpen) messages.scrollToPosition(list.size() - 1);
        });
    }

    private class Adapter extends RecyclerView.Adapter<Holder> {
        @NonNull
        @Override
        public Holder onCreateViewHolder(@NonNull ViewGroup parent, int viewType) {
            return new Holder(LayoutInflater.from(activity).inflate(R.layout.mt_chat_message, parent, false));
        }

        @Override
        public void onBindViewHolder(@NonNull Holder holder, int position) {
            String message = list.get(position);
            // цвет полоски = первый код {RRGGBB}; фигурные скобки из обычного текста не считаются
            int color = Color.WHITE;
            if (message.matches("(?s)^\\{[0-9A-Fa-f]{6}\\}.*")) {
                color = Color.parseColor("#" + message.substring(1, 7));
            }
            holder.divider.setBackgroundColor(color);
            holder.text.setText(Utils.transfromColors(message));
        }

        @Override
        public int getItemCount() {
            return list.size();
        }
    }

    private class Holder extends RecyclerView.ViewHolder {
        final TextView text;
        final View divider;

        Holder(View view) {
            super(view);
            text = view.findViewById(R.id.msg_text);
            divider = view.findViewById(R.id.msg_divider);
            text.setOnClickListener(v -> {
                if (isOpen) close();
                else open();
            });
        }
    }
}
