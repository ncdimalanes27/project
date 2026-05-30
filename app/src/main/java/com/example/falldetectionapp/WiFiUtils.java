package com.example.falldetectionapp;

import android.annotation.SuppressLint;
import android.content.Context;
import android.net.ConnectivityManager;
import android.net.NetworkInfo;
import android.net.wifi.ScanResult;
import android.net.wifi.WifiInfo;
import android.net.wifi.WifiManager;

import java.util.ArrayList;
import java.util.List;

public class WiFiUtils {
    private Context context;
    private WifiManager wifiManager;

    public WiFiUtils(Context context) {
        this.context = context;
        this.wifiManager = (WifiManager) context.getApplicationContext().getSystemService(Context.WIFI_SERVICE);
    }

    public String getCurrentWiFiSSID() {
        WifiInfo info = wifiManager.getConnectionInfo();
        if (info != null) {
            String ssid = info.getSSID();
            if (ssid.startsWith("\"") && ssid.endsWith("\"")) {
                ssid = ssid.substring(1, ssid.length() - 1);
            }
            return ssid;
        }
        return "Not Connected";
    }

    @SuppressLint("MissingPermission")
    public List<String> scanWiFiNetworks() {
        List<String> ssids = new ArrayList<>();
        if (wifiManager != null) {
            wifiManager.startScan();
            List<ScanResult> results = wifiManager.getScanResults();
            if (results != null) {
                for (ScanResult result : results) {
                    if (result.SSID != null && !result.SSID.isEmpty() && !ssids.contains(result.SSID)) {
                        ssids.add(result.SSID);
                    }
                }
            }
        }
        return ssids;
    }
}
