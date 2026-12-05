package io.github.deepshawn.liquidui;

import android.app.Activity;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Intent;
import android.content.res.Configuration;
import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Color;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.provider.Settings;
import android.text.Editable;
import android.text.TextWatcher;
import android.view.InputDevice;
import android.view.KeyEvent;
import android.view.MotionEvent;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;
import android.view.inputmethod.EditorInfo;
import android.view.inputmethod.InputMethodManager;
import android.widget.EditText;
import android.widget.FrameLayout;
import java.nio.charset.StandardCharsets;

public final class MainActivity extends Activity {
    static { System.loadLibrary("liquidui_android"); }

    private static native long create();
    private static native void destroy(long handle);
    private static native void appearance(long handle, boolean dark, boolean reduced);
    private static native boolean draw(long handle, Bitmap bitmap, float scale, double time);
    private static native void pointer(long handle, int phase, float x, float y, boolean touch);
    private static native void scroll(long handle, float x, float y, float delta);
    private static native boolean key(long handle, int key, int modifiers);
    private static native String[] field(long handle);
    private static native void text(long handle, byte[] value);
    private static native String takeCopy(long handle);
    private static native String takeUrl(long handle);

    private long model;
    private GlassView surface;
    private EditText editor;
    private boolean syncing;
    private boolean editing;

    @Override protected void onCreate(Bundle bundle) {
        super.onCreate(bundle);
        model = create();
        final boolean dark = (getResources().getConfiguration().uiMode & Configuration.UI_MODE_NIGHT_MASK)
                == Configuration.UI_MODE_NIGHT_YES;
        final boolean reduce = Settings.Global.getFloat(
                getContentResolver(), Settings.Global.ANIMATOR_DURATION_SCALE, 1f) == 0;
        appearance(model, dark, reduce);
        FrameLayout layout = new FrameLayout(this);
        layout.setBackgroundColor(dark ? 0xff0a0a0a : Color.WHITE);
        surface = new GlassView();
        surface.setFocusableInTouchMode(true);
        layout.addView(surface, new FrameLayout.LayoutParams(-1, -1));
        editor = new EditText(this);
        editor.setSingleLine(true);
        editor.setAlpha(0f);
        editor.setContentDescription("LiquidUI text field");
        editor.setImeOptions(EditorInfo.IME_ACTION_DONE);
        layout.addView(editor, new FrameLayout.LayoutParams(1, 1));
        editor.addTextChangedListener(new TextWatcher() {
            public void beforeTextChanged(CharSequence value, int start, int count, int after) {}
            public void onTextChanged(CharSequence value, int start, int before, int count) {
                if (syncing || !editing) return;
                text(model, value.toString().getBytes(StandardCharsets.UTF_8));
                surface.invalidate();
            }
            public void afterTextChanged(Editable value) {}
        });
        editor.setOnEditorActionListener((field, action, event) -> {
            key(model, 2, 0);
            sync();
            return true;
        });
        if (Build.VERSION.SDK_INT >= 30) {
            getWindow().setDecorFitsSystemWindows(false);
            layout.setOnApplyWindowInsetsListener((view, insets) -> {
                var chrome = insets.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
                var keyboard = insets.getInsets(WindowInsets.Type.ime());
                view.setPadding(chrome.left, chrome.top, chrome.right, Math.max(chrome.bottom, keyboard.bottom));
                return WindowInsets.CONSUMED;
            });
            final int bars = WindowInsetsController.APPEARANCE_LIGHT_STATUS_BARS | WindowInsetsController.APPEARANCE_LIGHT_NAVIGATION_BARS;
            var controller = getWindow().getInsetsController();
            if (controller != null) controller.setSystemBarsAppearance(dark ? 0 : bars, bars);
        } else {
            getWindow().setStatusBarColor(dark ? 0xff0a0a0a : Color.WHITE);
            getWindow().getDecorView().setSystemUiVisibility(dark ? 0 : View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR);
        }
        setContentView(layout);
        surface.requestFocus();
    }

    @Override protected void onDestroy() {
        if (model != 0) {
            destroy(model);
            model = 0;
        }
        super.onDestroy();
    }

    @Override public void onBackPressed() {
        if (model != 0 && key(model, 13, 0)) sync();
        else super.onBackPressed();
    }

    @Override public boolean dispatchKeyEvent(KeyEvent event) {
        if (model == 0 || event.getAction() != KeyEvent.ACTION_DOWN) return super.dispatchKeyEvent(event);
        int code;
        switch (event.getKeyCode()) {
            case KeyEvent.KEYCODE_TAB: code = 1; break;
            case KeyEvent.KEYCODE_ENTER: code = 2; break;
            case KeyEvent.KEYCODE_ESCAPE: code = 3; break;
            case KeyEvent.KEYCODE_DPAD_LEFT: code = 5; break;
            case KeyEvent.KEYCODE_DPAD_RIGHT: code = 6; break;
            case KeyEvent.KEYCODE_DPAD_UP: code = 7; break;
            case KeyEvent.KEYCODE_DPAD_DOWN: code = 8; break;
            case KeyEvent.KEYCODE_MOVE_HOME: code = 9; break;
            case KeyEvent.KEYCODE_MOVE_END: code = 10; break;
            case KeyEvent.KEYCODE_SLASH: code = 11; break;
            case KeyEvent.KEYCODE_SPACE: code = 12; break;
            default: return super.dispatchKeyEvent(event);
        }
        if (!key(model, code, (event.isShiftPressed() ? 1 : 0) | (event.isCtrlPressed() ? 2 : 0))) return super.dispatchKeyEvent(event);
        sync();
        return true;
    }

    private void sync() {
        var keyboard = getSystemService(InputMethodManager.class);
        String[] active = field(model);
        syncing = true;
        if (active != null) {
            editor.setContentDescription(active[1]);
            editor.setImeOptions(active[2].equals("search") ? EditorInfo.IME_ACTION_SEARCH : EditorInfo.IME_ACTION_DONE);
            if (!editor.getText().toString().equals(active[0])) {
                editor.setText(active[0]);
                editor.setSelection(editor.getText().length());
            }
            if (!editing) {
                editor.requestFocus();
                if (keyboard != null) keyboard.showSoftInput(editor, InputMethodManager.SHOW_IMPLICIT);
            }
            editing = true;
        } else if (editing) {
            editing = false;
            if (keyboard != null) keyboard.hideSoftInputFromWindow(editor.getWindowToken(), 0);
            surface.requestFocus();
        }
        syncing = false;
        String copied = takeCopy(model);
        if (copied != null) {
            var clipboard = getSystemService(ClipboardManager.class);
            if (clipboard != null) clipboard.setPrimaryClip(ClipData.newPlainText("LiquidUI", copied));
        }
        String url = takeUrl(model);
        if (url != null) {
            Intent intent = new Intent(Intent.ACTION_VIEW, Uri.parse(url));
            try { startActivity(intent); } catch (android.content.ActivityNotFoundException ignored) {}
        }
        surface.invalidate();
    }

    private final class GlassView extends View {
        private Bitmap frame;
        private int primary = -1;

        GlassView() {
            super(MainActivity.this);
            setContentDescription("LiquidUI components");
        }

        @Override protected void onSizeChanged(int w, int h, int oldW, int oldH) {
            if (frame != null) frame.recycle();
            frame = w > 0 && h > 0 ? Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888) : null;
            if (frame != null) frame.setDensity(Bitmap.DENSITY_NONE);
        }

        @Override protected void onDraw(Canvas canvas) {
            if (model == 0 || frame == null) return;
            boolean moving = MainActivity.draw(model, frame, getResources().getDisplayMetrics().density, System.nanoTime() / 1e9);
            canvas.drawBitmap(frame, 0, 0, null);
            if (moving) postInvalidateOnAnimation();
        }

        @Override public boolean onGenericMotionEvent(MotionEvent event) {
            if (event.isFromSource(InputDevice.SOURCE_CLASS_POINTER) && event.getActionMasked() == MotionEvent.ACTION_SCROLL) {
                float density = getResources().getDisplayMetrics().density;
                scroll(model, event.getX() / density, event.getY() / density, -event.getAxisValue(MotionEvent.AXIS_VSCROLL) * 48);
                invalidate();
                return true;
            }
            if (event.getActionMasked() == MotionEvent.ACTION_BUTTON_PRESS
                    && event.getActionButton() == MotionEvent.BUTTON_SECONDARY) {
                float density = getResources().getDisplayMetrics().density;
                pointer(model, 4, event.getX() / density, event.getY() / density, false);
                invalidate();
                return true;
            }
            return super.onGenericMotionEvent(event);
        }

        @Override public boolean onTouchEvent(MotionEvent event) {
            if (model == 0) return false;
            int action = event.getActionMasked();
            int index = event.getActionIndex();
            if (action == MotionEvent.ACTION_DOWN) primary = event.getPointerId(index);
            if (action == MotionEvent.ACTION_MOVE) index = event.findPointerIndex(primary);
            if (index < 0 || event.getPointerId(index) != primary) return true;
            int phase;
            switch (action) {
                case MotionEvent.ACTION_DOWN: phase = 0; break;
                case MotionEvent.ACTION_MOVE: phase = 1; break;
                case MotionEvent.ACTION_UP: case MotionEvent.ACTION_POINTER_UP: phase = 2; break;
                case MotionEvent.ACTION_CANCEL: phase = 3; break;
                default: return true;
            }
            float density = getResources().getDisplayMetrics().density;
            pointer(model, phase, event.getX(index) / density, event.getY(index) / density,
                    event.getToolType(index) != MotionEvent.TOOL_TYPE_MOUSE);
            if (phase == 2 || phase == 3) {
                primary = -1;
                if (phase == 2) performClick();
                sync();
            } else invalidate();
            return true;
        }

        @Override public boolean performClick() {
            super.performClick();
            return true;
        }
    }
}
