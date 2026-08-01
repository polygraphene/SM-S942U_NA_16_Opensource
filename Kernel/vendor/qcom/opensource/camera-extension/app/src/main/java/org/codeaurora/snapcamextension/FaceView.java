/*
Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
SPDX-License-Identifier: BSD-3-Clause-Clear

Copyright (C) 2011 The Android Open Source Project

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

     http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/
package org.codeaurora.snapcamextension;

import android.content.Context;
import android.content.res.Resources;
import android.graphics.Canvas;
import android.graphics.Matrix;
import android.graphics.Paint;
import android.graphics.Color;
import android.graphics.Paint.Style;
import android.graphics.RectF;
import android.hardware.Camera.Face;
import android.os.Handler;
import android.os.Message;
import android.util.AttributeSet;
import android.view.View;
import android.util.Log;


public class FaceView extends View {
    protected static final String TAG = "snapExt_FaceView";

    // The value for android.hardware.Camera.setDisplayOrientation.
    protected int mDisplayOrientation;
    // The orientation compensation for the face indicator to make it look
    // correctly in all device orientations. Ex: if the value is 90, the
    // indicator should be rotated 90 degrees counter-clockwise.
    protected int mOrientation;
    protected boolean mMirror;
    protected boolean mPause;
    protected Matrix mMatrix = new Matrix();
    protected RectF mRect = new RectF();
    // As face detection can be flaky, we add a layer of filtering on top of it
    // to avoid rapid changes in state (eg, flickering between has faces and
    // not having faces)
    private Face[] mFaces;
    private Face[] mPendingFaces;
    protected int mColor;
    protected final int mFocusingColor;
    private final int mFocusedColor;
    private final int mFailColor;
    protected Paint mPaint;
    protected Paint mTextPaint;
    float mTextSize;
    protected Paint mHeadTorsePaint;
    protected Paint mPointPaint;
    protected Paint mPaintInvisible;
    protected Paint mPaintUnknown;
    protected volatile boolean mBlocked;
    private SettingsManager mSettingsManager;
    protected int mRatio;
    protected int mUncroppedHeight;

    private final int smile_threashold_no_smile = 30;
    private final int smile_threashold_small_smile = 60;
    private final int blink_threshold = 60;

    protected static final int MSG_SWITCH_FACES = 1;
    protected static final int SWITCH_DELAY = 70;
    protected int mDisplayRotation = 0;
    protected boolean mStateSwitchPending = false;
    private static final int textColor = 0xFFFF1493;

    private int[]mFaceROI;
    private int[]mFaceAngle;
    private int mFaceNm;
    private float[]mFaceContour;
    private int[]mContourVisible;
    private Handler mHandler = new Handler() {
        @Override
        public void handleMessage(Message msg) {
            switch (msg.what) {
                case MSG_SWITCH_FACES:
                    mStateSwitchPending = false;
                    mFaces = mPendingFaces;
                    invalidate();
                    break;
            }
        }
    };

    public FaceView(Context context, AttributeSet attrs) {
        super(context, attrs);
        Resources res = getResources();
        mSettingsManager = SettingsManager.getInstance();
        mFocusingColor = res.getColor(R.color.face_detect_start);
        mFocusedColor = res.getColor(R.color.face_detect_success);
        mFailColor = res.getColor(R.color.face_detect_fail);
        mColor = mFocusingColor;
        mPaint = new Paint();
        mPaint.setAntiAlias(true);
        mPaint.setStyle(Style.STROKE);
        mPaint.setStrokeWidth(res.getDimension(R.dimen.face_circle_stroke));
        mPaint.setDither(true);
        mPaint.setColor(Color.WHITE);//setColor(0xFFFFFF00);
        mPaint.setStrokeCap(Paint.Cap.ROUND);

        mPointPaint = getPointPaint(Color.BLUE,res);
        mPaintInvisible = getPointPaint(Color.RED,res);
        mPaintUnknown = getPointPaint(Color.DKGRAY,res);
        mHeadTorsePaint = getPointPaint(Color.WHITE,res);

        mTextPaint = new Paint();
        mTextPaint.setAntiAlias(true);
        mTextSize = (15 * getResources().getDisplayMetrics().density);
        mTextPaint.setTextSize(mTextSize);
        mTextPaint.setStrokeWidth(2);
        mTextPaint.setColor(textColor);

    }

    private Paint getPointPaint(int color,Resources res){
        Paint paint = new Paint();
        paint.setAntiAlias(true);
        paint.setStyle(Style.STROKE);
        paint.setStrokeWidth(res.getDimension(R.dimen.face_points_stroke));
        paint.setDither(true);
        paint.setColor(color);
        paint.setStrokeCap(Paint.Cap.ROUND);
        return paint;
    }

public void setWidthRatio(int ratio){
mRatio = ratio;
}

    public void setFaceRoi(int[] face_roi,int face_num) {
        Log.v(TAG, "Num of faces=" + face_num+",face_roi="+face_roi);
            if (face_roi != null) {
                mFaceROI = face_roi;
            }
            mFaceNm = face_num;
            if (!mBlocked && (mFaceROI != null) && (mFaceROI.length > 0) && mFaceNm > 0) {
                postInvalidate();
            }
    }
    public void setFaceContour(float[]point,int[]visible){
        if (point != null) {
            mFaceContour = point;
        }
        if(visible != null){
            mContourVisible = visible;
        }
        if (!mBlocked && mFaceContour != null) {
            postInvalidate();
        }
    }
    public void setFaceAngle(int[]faceAngle){
        if (faceAngle != null) {
            mFaceAngle = faceAngle;
        }
        if (!mBlocked && (mFaceAngle != null) && (mFaceAngle.length > 0) && mFaceNm > 0) {
            postInvalidate();
        }
    }
    public void reFreshDrawing(){
        if (!mBlocked) {
            postInvalidate();
        }
    }



    public boolean faceExists() {
        return (mFaces != null && mFaces.length > 0);
    }



    public void pause() {
        mPause = true;
    }

    public void resume() {
        mPause = false;
    }

    public void setBlockDraw(boolean block) {
        mBlocked = block;
    }

    public void setDisplayRotation(int orientation) {
        mDisplayRotation = orientation;
    }
    private void drawFaceROI(Canvas canvas){
        if(!mSettingsManager.isEnableFeature(mSettingsManager.KEY_FACE_DETECTION)) {
            return;
        }
        int angleI = 0;
        int roi = 0;
        for (int i = 0; i < mFaceNm; i++) {
            if (mFaceROI != null && roi < mFaceROI.length - 3) {
                mRect.set(mFaceROI[roi], mFaceROI[roi + 1], mFaceROI[roi + 2], mFaceROI[roi + 3]);
                //mMatrix.mapRect(mRect);
                mPaint.setColor(mFocusedColor);
                canvas.drawRect(mRect, mPaint);

                roi = roi + 4;

                if (mSettingsManager.isEnableFeature(mSettingsManager.KEY_FACE_ANGLE) && mFaceAngle != null && angleI < mFaceAngle.length - 2) {
                    float y = mRect.bottom + mTextSize;
                    float x = mRect.left ;
                    float width = (mRect.right - mRect.left)/10;
                    String text = String.valueOf(mFaceAngle[angleI]);
                    canvas.drawText(String.valueOf(mFaceAngle[angleI]), x, y, mTextPaint);
                    if(width < 20){
                        width = 25;
                    }
                    x = x + text.length()*width;
                    canvas.drawText(",", x, y, mTextPaint);
                    x = x + width;
                    canvas.drawText(String.valueOf(mFaceAngle[angleI + 1]), x, y, mTextPaint);
                    text = String.valueOf(mFaceAngle[angleI + 1]);
                    x = x + text.length()*width;
                    canvas.drawText(",", x, y, mTextPaint);
                    x = x + width;
                    canvas.drawText(String.valueOf(mFaceAngle[angleI + 2]), x, y, mTextPaint);
                    angleI = angleI + 3;
                }
            }
        }

    }
    private void drawFaceContour(Canvas canvas){
        if(!mSettingsManager.isEnableFeature(mSettingsManager.KEY_FACIAL_CONTOUR)) {
            return;
        }
        if (mFaceContour != null && mFaceContour.length != 0){
            int visnum = 0;
            int invisnum = 0;
            int unknnum = 0;

                for (int i = 0; i < mContourVisible.length; i++) {
                    if (mContourVisible[i] == 1) {
                        visnum++;
                    } else if (mContourVisible[i] == 0) {
                        invisnum++;
                    } else if (mContourVisible[i] == -1) {
                        unknnum++;
                    }
                }
                float[] points_visible = new float[visnum*2];
                float[] points_invisible = new float[invisnum*2];
                float[] points_unknown = new float[unknnum*2];
                int visi = 0;
                int invisi = 0;
                int unknwi = 0;
                int pointi = 0;
                for (int i = 0; i < mContourVisible.length && pointi < mFaceContour.length - 1; i ++) {
                    if (mContourVisible[i] == 1) {
                        points_visible[visi] = mFaceContour[pointi];
                        points_visible[visi + 1] = mFaceContour[pointi + 1];
                        visi = visi + 2;
                    } else if (mContourVisible[i] == 0) {
                        points_invisible[invisi] = mFaceContour[pointi];
                        points_invisible[invisi + 1] = mFaceContour[pointi + 1];
                        invisi = invisi +2;
                    } else if (mContourVisible[i] == -1) {
                        points_unknown[unknwi] = mFaceContour[pointi];
                        points_unknown[unknwi + 1] = mFaceContour[pointi + 1];
                        unknwi = unknwi + 2;
                    }
                    pointi = pointi + 2;
                }
                canvas.drawPoints(points_visible, mPointPaint);
                canvas.drawPoints(points_invisible, mPaintInvisible);
                canvas.drawPoints(points_unknown, mPaintUnknown);
            }
    }
    @Override
    protected void onDraw(Canvas canvas) {
        if (!mBlocked) {
            int rw, rh;
            rw = getWidth();
            rh = getHeight();
            // Prepare the matrix.
          // int dh = rh/2 - 960/2;
          // Util.prepareMatrix(mMatrix, false, 0, rw, rh);
            // Focus indicator is directional. Rotate the matrix and the canvas
            // so it looks correctly in all orientations.
            canvas.save();
            drawFaceROI(canvas);
            drawFaceContour(canvas);
            canvas.restore();
            super.onDraw(canvas);
        }
    }
}

