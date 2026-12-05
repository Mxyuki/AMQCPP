package io.github.mxyuki.amqclient;

import android.content.Intent;
import android.graphics.Insets;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsAnimation;

import androidx.core.content.FileProvider;

import org.qtproject.qt.android.bindings.QtActivity;

import java.io.File;
import java.util.List;

// Reports how much of the app's view the system bars and the keyboard cover, measured from the window insets
// Android sends, because Qt's own keyboard handling misbehaves on some devices (Samsung One UI). Also opens the
// keyboard when Qt's request does not, and hands a downloaded update to the system installer.
public class AmqActivity extends QtActivity {
    private static AmqActivity s_instance;
    // The native side registers its methods once Qt has started; nothing is reported before that.
    private static volatile boolean s_attached;

    private static native void insetsChanged(int top, int left, int right, int bottom, int keyboard);

    @Override
    public void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        s_instance = this;
        getWindow().getDecorView().getViewTreeObserver().addOnGlobalLayoutListener(this::reportInsets);
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.R)
            return;
        // On the content view: Qt sets and clears its own callback on the decor view while the keyboard opens.
        findViewById(android.R.id.content).setWindowInsetsAnimationCallback(
            new WindowInsetsAnimation.Callback(WindowInsetsAnimation.Callback.DISPATCH_MODE_CONTINUE_ON_SUBTREE) {
                @Override
                public WindowInsets onProgress(WindowInsets insets, List<WindowInsetsAnimation> animations) {
                    report(insets);
                    return insets;
                }

                @Override
                public void onEnd(WindowInsetsAnimation animation) {
                    reportInsets();
                }
            });
    }

    public static void attach() {
        s_attached = true;
        AmqActivity activity = s_instance;
        if (activity != null)
            activity.runOnUiThread(activity::reportInsets);
    }

    private void reportInsets() {
        WindowInsets insets = getWindow().getDecorView().getRootWindowInsets();
        if (insets != null)
            report(insets);
    }

    // Each inset is the part of the app's own view it overlaps, so a view the system already moved or shrank for
    // the bars or the keyboard reports nothing more.
    private void report(WindowInsets insets) {
        if (!s_attached || Build.VERSION.SDK_INT < Build.VERSION_CODES.R)
            return;
        View decor = getWindow().getDecorView();
        View content = findViewById(android.R.id.content);
        if (content == null)
            return;
        int[] location = new int[2];
        content.getLocationInWindow(location);
        int contentTop = location[1];
        int contentBottom = contentTop + content.getHeight();
        int windowHeight = decor.getHeight();
        Insets bars = insets.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
        Insets ime = insets.getInsets(WindowInsets.Type.ime());
        int top = Math.max(0, bars.top - contentTop);
        int bottom = Math.max(0, contentBottom - (windowHeight - bars.bottom));
        int keyboard = Math.max(0, contentBottom - (windowHeight - ime.bottom));
        insetsChanged(top, bars.left, bars.right, bottom, keyboard);
    }

    public static void showKeyboard() {
        AmqActivity activity = s_instance;
        if (activity == null || Build.VERSION.SDK_INT < Build.VERSION_CODES.R)
            return;
        activity.runOnUiThread(() -> activity.getWindow().getInsetsController().show(WindowInsets.Type.ime()));
    }

    public static boolean installPackage(String path) {
        AmqActivity activity = s_instance;
        if (activity == null)
            return false;
        Uri uri = FileProvider.getUriForFile(activity, activity.getPackageName() + ".qtprovider", new File(path));
        Intent intent = new Intent(Intent.ACTION_VIEW);
        intent.setDataAndType(uri, "application/vnd.android.package-archive");
        intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION | Intent.FLAG_ACTIVITY_NEW_TASK);
        activity.startActivity(intent);
        return true;
    }
}
