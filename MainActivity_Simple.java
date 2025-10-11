// Simple test version of MainActivity to isolate crash issues
// Replace your current MainActivity.java with this temporarily

package com.billw.esp32motorcontrol;

import android.app.Activity;
import android.os.Bundle;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Button;
import android.view.View;

public class MainActivity extends Activity {
    
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        
        try {
            // Create layout programmatically to avoid XML issues
            LinearLayout layout = new LinearLayout(this);
            layout.setOrientation(LinearLayout.VERTICAL);
            layout.setPadding(50, 50, 50, 50);
            
            // Title
            TextView title = new TextView(this);
            title.setText("ESP32 Motor Control - Test Version");
            title.setTextSize(24);
            title.setPadding(0, 0, 0, 30);
            layout.addView(title);
            
            // Status text
            TextView status = new TextView(this);
            status.setText("App started successfully!");
            status.setTextSize(16);
            status.setPadding(0, 0, 0, 20);
            layout.addView(status);
            
            // Test button
            Button testButton = new Button(this);
            testButton.setText("Test Button");
            testButton.setOnClickListener(new View.OnClickListener() {
                @Override
                public void onClick(View v) {
                    status.setText("Button clicked - App is working!");
                }
            });
            layout.addView(testButton);
            
            setContentView(layout);
            
        } catch (Exception e) {
            // If even this simple version crashes, show the error
            TextView errorView = new TextView(this);
            errorView.setText("Error: " + e.getMessage());
            errorView.setTextSize(16);
            errorView.setPadding(50, 50, 50, 50);
            setContentView(errorView);
        }
    }
}