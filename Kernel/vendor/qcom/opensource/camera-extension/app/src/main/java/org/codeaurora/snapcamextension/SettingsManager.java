/*
    Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
    SPDX-License-Identifier: BSD-3-Clause-Clear
*/
package org.codeaurora.snapcamextension;

import android.content.Context;
import android.content.SharedPreferences;

import java.util.ArrayList;
import java.util.List;
import android.util.Log;

public class SettingsManager {
    private String mSharePreferenceNm = "FDfeature";
    private Context mContext;
    private String TAG = "snapExt_SettingsManager";
    private static SettingsManager sInstance;
    public static final String KEY_FD_GAZE = "pref_camera2_fd_gaze_key";
    public static final String KEY_FD_BLINK = "pref_camera2_fd_blink_key";
    public static final String KEY_FD_GENDER = "pref_camera2_fd_gender_key";
    public static final String KEY_FD_FACE_EXPRESSION = "pref_camera2_fd_face_expression_key";
    public static final String KEY_FACIAL_CONTOUR = "pref_camera2_facial_contour_key";
    public static final String KEY_FACIAL_CONTOUR_VISIBILITY = "pref_camera2_fd_contour_visibility_key";
    public static final String KEY_FACE_DETECTION = "pref_camera_facedetection_key";
    public static final String KEY_UPPER_BODY_DETECTION = "pref_camera2_upper_body_detection_key";
    public static final String KEY_PET_DETECTION = "pref_camera2_pet_detection_key";
    public static final String KEY_FACE_ANGLE = "pref_camera2_face_angle_key";

   public SettingsManager(Context context) {
       mContext = context;

   }
    public static SettingsManager createInstance(Context context) {
        if (sInstance == null) {
            sInstance = new SettingsManager(context.getApplicationContext());
        }
        return sInstance;
    }

    public static SettingsManager getInstance() {
        return sInstance;
    }
    public void setKeyValue(String key, String value) {
        boolean isSuccess = false;
        if (value != "" && value != null) {
            setPreferenceValue(key, value);
        }

    }
    public boolean isEnableFeature(String key){
       String value = getKeyValue(key);
       if(value != null && !value.equals("0")){
           return true;
       }
       return false;
    }
    public String getKeyValue(String key) {
        String prefName = getSharedPreferencesName(mSharePreferenceNm);;
        SharedPreferences sharedPreferences = mContext.getSharedPreferences(prefName,
                Context.MODE_PRIVATE);
        return sharedPreferences.getString(key, "-1");
    }

    private boolean setPreferenceValue(String key, String value) {
        boolean result = false;
        String prefName = getSharedPreferencesName(mSharePreferenceNm);
        SharedPreferences sharedPreferences = mContext.getSharedPreferences(prefName,
                Context.MODE_PRIVATE);
        String prefValue = sharedPreferences.getString(key, "");
        if (prefValue != value) {
            SharedPreferences.Editor editor = sharedPreferences.edit();
            editor.putString(key, value);
            editor.apply();
            result = true;
        }
        return result;
    }

    private String getSharedPreferencesName(String prefTag) {
        return mContext.getPackageName() + "_preferences_" + prefTag;
    }

    public String getPositionValue(int position){
      String key = getKey(position);
       return getKeyValue(key);
    }
    public void setPositionValue(int position){
        String key = getKey(position);
        String pre_value = getKeyValue(key);
        String value ="1";
        if(pre_value.equals("0")){
            value ="1";
        }else if(pre_value.equals("1")){
            value ="0";
        }
         setKeyValue(key,value);
    }
    public void initKeyValues(String[]keylist){
       for (int i = 0 ; i < keylist.length; i++){
           String key = getKey(i);
           String value = getKeyValue(key);
           if(value.equals("-1")){
               if(key.equals(KEY_FACE_DETECTION)){
                   setKeyValue(key,"1");
               }else{
                   setKeyValue(key, "0");
               }

           }
       }
    }

    private String getKey(int position){
        String key = "";
        switch(position){
            case 0:
                key = KEY_FACE_DETECTION;
                break;
            case 1:
                key = KEY_FACIAL_CONTOUR;
                break;
            case 2:
                key = KEY_FACE_ANGLE;
                break;
            case 3:
                key = KEY_PET_DETECTION;
                break;
            case 4:
                key = KEY_UPPER_BODY_DETECTION;
                break;
            case 5:
                key = KEY_FD_GAZE;
                break;
            case 6:
                key = KEY_FD_BLINK;
                break;
            case 7:
                key = KEY_FD_GENDER;
                break;
        }
        return key;
    }

}
