/*
    Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
    SPDX-License-Identifier: BSD-3-Clause-Clear
*/
package org.codeaurora.snapcamextension;

import android.Manifest;
import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.pm.PackageManager;
import android.content.res.Configuration;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.net.Uri;
import android.os.Bundle;
import android.os.Environment;
import android.provider.Settings;
import android.widget.Toast;
import android.util.DisplayMetrics;
import android.util.Log;
import android.view.Menu;
import android.view.MenuItem;
import android.view.View;
import android.view.WindowManager;
import android.widget.AdapterView;
import android.widget.GridView;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.RelativeLayout;
import android.support.v7.widget.LinearLayoutManager;
import android.support.v7.widget.RecyclerView;
import java.io.File;
import java.io.FileOutputStream;
import java.util.ArrayList;
import java.util.Arrays;


public class MainActivity extends Activity {
    private String imagePath = "/sdcard/DCIM/extendCamera/";
    private String dumpFilePath = "/sdcard/DCIM/dumpFile";
    private boolean mPermissionGrand;
    private int mNumPermissionsToRequest = 1;
    private String TAG = "snapExt_MainActivity";
    private RelativeLayout mGridLayout;
    private RelativeLayout mImgLayout;
    private View mGridView;
    private View mBackBtn;
    private View mNextBtn;
    private View mPreviousBtn;
    private ImageView mImgView;
    private int mPosition;
    private RecyclerView mControlView;
    private ControlAdapter mControlAdapter;
    private SettingsManager mSettingsManager;
    private Util mUtil ;
    private FaceView mFaceView;
    private String[] mControlList = {"FaceDetec","FacePoint","FaceAngle","PetDetec","BodyROI","EyeGaze","EyeBlink","Gender"};
    private DisplayMetrics displayMetrics;
    private int[]mImageLocInWin = new int[2];
    String[] permissionsToRequest = new String[mNumPermissionsToRequest];
    Bitmap mCurBitmap;

    int faceInfo_size = 3060;
    int faceROI_Size = 40;
    int faceMark_size = 56;
    int faceCount_size = 2716;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        Log.i(TAG,"onCreate mPermissionGrand="+mPermissionGrand);
        if(!mPermissionGrand){
            checkPermission();
        }
    }

private void init() {
    Log.i(TAG, "init");
    SettingsManager.createInstance(this);
    displayMetrics = new DisplayMetrics();
    WindowManager wm = (WindowManager) this.getSystemService(Context.WINDOW_SERVICE);
    wm.getDefaultDisplay().getMetrics(displayMetrics);
    mUtil = new Util(this);
    mSettingsManager = SettingsManager.getInstance();
    mSettingsManager.initKeyValues(mControlList);
    //nativeTest();
    initFDService();

    String contourV = mSettingsManager.getKeyValue(mSettingsManager.KEY_FACIAL_CONTOUR);
    setFDFeature(Integer.valueOf(contourV));
    setContentView(R.layout.activity_main);
    mImgLayout = (RelativeLayout)findViewById(R.id.imagelayout);
    mGridLayout = (RelativeLayout)findViewById(R.id.gridlayout);
    //mSettingView = findViewById(R.id.setting);
    //mControlView = findViewById(R.id.control_layout);
    mGridView = findViewById(R.id.grid);
    mBackBtn = findViewById(R.id.back);
    mNextBtn = findViewById(R.id.next);
    mPreviousBtn = findViewById(R.id.previous);
    mImgView = findViewById(R.id.imageid);
    mFaceView = findViewById(R.id.face_view);
    mControlView = (RecyclerView) findViewById(R.id.control_layout);
    mControlView.setLayoutManager(new LinearLayoutManager(this,
            LinearLayoutManager.HORIZONTAL, false));
    mControlAdapter = new ControlAdapter(mControlList,this);
    //mSettingsManager.initKeyValues(mControlList);
    mControlAdapter.setOnItemClickListener(new ControlAdapter.OnItemClickListener() {
        @Override
        public int onItemClick(int mode) {
            if(mode != 1) {
                mSettingsManager.setPositionValue(mode);
            }
            drawFdFeatures(mCurBitmap);
            return 0;
        }
    });
    mControlView.setAdapter(mControlAdapter);
    GridView gridView = findViewById(R.id.grid);
    File directory = new File(imagePath);
    if(!directory.exists() || !directory.isDirectory()){
        directory.mkdirs();
    }
    ArrayList<String> images = new ArrayList<>();;
    mUtil.listFilesInDirectory(directory,images);
    //ArrayList<String> images  = mUtil.getImages(imagePath);
    ImageAdapter adapter = new ImageAdapter(this, images);
    gridView.setAdapter(adapter);
    gridView.setOnItemClickListener(new AdapterView.OnItemClickListener() {
        @Override
        public void onItemClick(AdapterView<?> parent, View view, int position, long id) {
            //mGridLayout.setVisibility(View.INVISIBLE);
            mGridView.setVisibility(View.INVISIBLE);
            mImgLayout.setVisibility(View.VISIBLE);
            Bitmap bm = BitmapFactory.decodeFile(images.get(position));
            mImgView.setImageBitmap(bm);
            mPosition = position;
            int[]locationOnScr = new  int[2];
            // mImgView.getLocationOnScreen(locationOnScr);
            if(mImageLocInWin[1] == 0 ) {
                mImgView.getLocationInWindow(mImageLocInWin);
            }
            drawFdFeatures(bm);
            mCurBitmap = bm;
        }
    });
    mBackBtn.setOnClickListener(new View.OnClickListener() {
        @Override
        public void onClick(View v) {
            //mGridLayout.setVisibility(View.VISIBLE);
            mGridView.setVisibility(View.VISIBLE);
            mImgLayout.setVisibility(View.INVISIBLE);
            mFaceView.setVisibility(View.INVISIBLE);
            mCurBitmap = null;
        }
    });
    mNextBtn.setOnClickListener(new View.OnClickListener() {
        @Override
        public void onClick(View v) {
            mPosition ++;
            if (mPosition == images.size()) {
                mPosition = 0;
            }
            Bitmap bm = BitmapFactory.decodeFile(images.get(mPosition));
            mImgView.setImageBitmap(bm);
            drawFdFeatures(bm);
            mCurBitmap = bm;

        }
    });
    mPreviousBtn.setOnClickListener(new View.OnClickListener() {
        @Override
        public void onClick(View v) {
            mPosition --;
            if(mPosition < 0){
                mPosition = images.size() -1;
            }
            Bitmap bm = BitmapFactory.decodeFile(images.get(mPosition));
            mImgView.setImageBitmap(bm);
            drawFdFeatures(bm);
            mCurBitmap = bm;
        }
    });

}
    private boolean checkPermission() {
        if (!Environment.isExternalStorageManager()) {
            Intent intent = new Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION);
            Uri uri = Uri.fromParts("package", getPackageName(), null);
            intent.setData(uri);
            startActivity(intent);
        }
        if (checkSelfPermission(Manifest.permission.READ_MEDIA_IMAGES)
                != PackageManager.PERMISSION_GRANTED) {
            permissionsToRequest[0] = Manifest.permission.READ_MEDIA_IMAGES;
            mPermissionGrand = false;
            Log.i(TAG,"requestPermissions");
            requestPermissions(permissionsToRequest, 1);
        }else{
            mPermissionGrand = true;
            init();
        }
        return mPermissionGrand;
    }
    public void updateFDFeature(){
        String contourV = mSettingsManager.getKeyValue(mSettingsManager.KEY_FACIAL_CONTOUR);
        setFDFeature(Integer.valueOf(contourV));
        drawFdFeatures(mCurBitmap);
    }

    private void setFaceInfo(byte[]result,int numFace,float ratioW,float downH){
        int[] faceRoi = new int[numFace*4];

            int faceROI_i = 32;
            int faceroi = 0;
            int count_num_i = 20+faceROI_Size+faceMark_size+12;
        int contourPointer = numFace * 300 * 2;
        float[] faceContour = new float[contourPointer];
        int[] contourVisible = new int[numFace * 300];
        int contouri = 0;
        int visiblei = 0;
        int faceAngle_i = 20+faceROI_Size+faceMark_size + faceCount_size + 8;
        int[] faceAngle = new int[numFace*3];
        int anglei = 0;
        for (int i = 0; i < numFace;i++ ) {
                if(mSettingsManager.isEnableFeature(mSettingsManager.KEY_FACE_DETECTION)) {
                    faceRoi[faceroi] = mUtil.byteArray2Int(result, faceROI_i);
                    Log.i(TAG,"  left = "+ faceRoi[faceroi]+",faceROI_i="+faceROI_i);
                    faceRoi[faceroi] = (int) (faceRoi[faceroi] * ratioW);
                    faceROI_i = faceROI_i + 4;
                    faceRoi[faceroi + 1] = mUtil.byteArray2Int(result, faceROI_i);
                    Log.i(TAG," top ="+faceRoi[faceroi + 1]);
                    faceRoi[faceroi + 1] = (int) (faceRoi[faceroi + 1] * ratioW + downH);
                    Log.i(TAG,"top ="+faceRoi[faceroi + 1]+
                            ",ratioW="+ratioW+",downH="+downH);
                    faceROI_i = faceROI_i + 4;
                    faceRoi[faceroi + 2] = mUtil.byteArray2Int(result, faceROI_i);
                    // faceRoi[i+2] =  faceRoi[i]+ mUtil.byteArray2Int(result, 40);
                    faceRoi[faceroi + 2] = (int) (faceRoi[faceroi] + faceRoi[faceroi + 2] * ratioW);
                    faceROI_i = faceROI_i + 4;
                    faceRoi[faceroi + 3] = mUtil.byteArray2Int(result, faceROI_i);
                    // faceRoi[i+3] = faceRoi[i+1]+mUtil.byteArray2Int(result, 44);
                    faceRoi[faceroi + 3] = (int) (faceRoi[faceroi + 1] + faceRoi[faceroi + 3] * ratioW);
                    Log.i(TAG, "faceRoi=" + faceRoi[faceroi] + "," + faceRoi[faceroi + 1] + "," + faceRoi[faceroi + 2] + "," + faceRoi[faceroi + 3]);
                    faceroi = faceroi + 4;
                    faceROI_i = faceROI_i + faceInfo_size - 12 ;
                    Log.i(TAG,"faceroi="+faceroi+",faceROI_i="+faceROI_i);
                }
                if(mSettingsManager.isEnableFeature(mSettingsManager.KEY_FACIAL_CONTOUR)) {

                    int faceContourNum = mUtil.byteArray2Int(result, count_num_i);

                    int faceContour_i = count_num_i + 4;
                    Log.i(TAG, "faceContourNum=" + faceContourNum + ",count_num_i=" + count_num_i+",contouri="+contouri);
                    for (int j = 0; j < 300;j++) {
                        faceContour[contouri] = mUtil.byteArray2Int(result, faceContour_i);
                        faceContour[contouri] =  faceContour[contouri]*ratioW;
                        faceContour_i = faceContour_i + 4;
                        faceContour[contouri+1] = mUtil.byteArray2Int(result, faceContour_i);
                        faceContour[contouri+1] = faceContour[contouri+1]*ratioW+downH;
                        contouri = contouri+2;
                        faceContour_i = faceContour_i + 4;
                    }

                    int contourVisible_i = faceContour_i;
                    Log.i(TAG, "contourVisible_i=" + contourVisible_i);

                    for (int k = 0; k < 300; k++) {
                        contourVisible[visiblei] = result[contourVisible_i];
                        contourVisible_i++;
                        visiblei++;
                    }
                    count_num_i = count_num_i + faceInfo_size;
            }
                if(mSettingsManager.isEnableFeature(mSettingsManager.KEY_FACE_ANGLE)){

                    faceAngle[anglei] = mUtil.byteArray2Int(result, faceAngle_i);
                    Log.i(TAG,"faceAngle_i="+faceAngle_i +", faceAngle[anglei]="+ faceAngle[anglei]);
                    faceAngle_i = faceAngle_i +4;
                    faceAngle[anglei+1] = mUtil.byteArray2Int(result, faceAngle_i);
                    faceAngle_i = faceAngle_i +4;
                    faceAngle[anglei+2] = mUtil.byteArray2Int(result, faceAngle_i);
                    Log.i(TAG,"mFaceAngle="+faceAngle[anglei]+","+faceAngle[anglei+1]+","+faceAngle[anglei+2]);
                    anglei = anglei +3;
                    faceAngle_i = faceAngle_i + faceInfo_size - 8;

                    Log.i(TAG,"faceAngle_i="+faceAngle_i);
                }
        }
        if(mSettingsManager.isEnableFeature(mSettingsManager.KEY_FACE_DETECTION)) {
            mFaceView.setFaceRoi(faceRoi, numFace);
        }
        if(mSettingsManager.isEnableFeature(mSettingsManager.KEY_FACIAL_CONTOUR)) {
            mFaceView.setFaceContour(faceContour, contourVisible);
        }
        if(mSettingsManager.isEnableFeature(mSettingsManager.KEY_FACE_ANGLE)) {
            mFaceView.setFaceAngle(faceAngle);
        }
        mFaceView.reFreshDrawing();
    }
private void drawFdFeatures(Bitmap bitmap){
        if(bitmap == null ){
            return;
        }
    String faceValue = mSettingsManager.getKeyValue(mSettingsManager.KEY_FACE_DETECTION);
    String contourValue = mSettingsManager.getKeyValue(mSettingsManager.KEY_FACIAL_CONTOUR);
    boolean isFaceDetection = faceValue != null &&  faceValue.equals("1") ? true : false;
    boolean isFaceContour = contourValue != null && contourValue.equals("0") ? false : true;
    byte[]data = mUtil.getNV12(bitmap);
    mUtil.writeFile(dumpFilePath,data);
    Log.i(TAG,"start nativeExecuteFDAlgo isFaceDetection="+isFaceDetection+",isFaceContour="+isFaceContour);
    byte[]result = nativeExecuteFDAlgo(data,bitmap.getWidth(),bitmap.getHeight(),isFaceDetection,isFaceContour);
    Log.i(TAG,"result arry="+Arrays.toString(result));
    int numFace = mUtil.byteArray2Int(result,12);
    float ratiow =(float) displayMetrics.widthPixels/bitmap.getWidth();
    float height = bitmap.getHeight()*ratiow;
    float downh = mImageLocInWin[1] -height/2;
    float  dh = (height -bitmap.getHeight())/2;
    float dw = (displayMetrics.widthPixels- bitmap.getWidth())/2;
    Log.i(TAG,"result numFace="+ numFace+",ratiow="+ratiow+",dh="+dh+",dw="+dw+
            ",height="+height+",bitmap.getHeight()="+bitmap.getHeight()+",ratiow="+ratiow
    +",downh="+downh+",mImageLocInWin[1]="+mImageLocInWin[1]);
    setFaceInfo(result,numFace,ratiow,downh);
    mFaceView.setVisibility(View.VISIBLE);
}
    @Override
    public void onRequestPermissionsResult(int requestCode,
                                           String permissions[], int[] grantResults) {
     Log.i(TAG,"grantResults="+grantResults);
        if (grantResults.length < 1) {
            return;
        }
        for(int i = 0;i < grantResults.length; i++){
            Log.i(TAG,"grantResults="+grantResults[i]);
            if(grantResults[i] == PackageManager.PERMISSION_GRANTED){
                if(!mPermissionGrand) {
                    init();
                    mPermissionGrand = true;
                }
            }
        }
    }

    @Override
    protected void onDestroy() {
        Log.i(TAG,"onDestroy");
        if(mPermissionGrand) {
            DestroyFDService();
        }
        super.onDestroy();
    }

    public SettingsManager getSettingsManager() {
        return mSettingsManager;
    }


    private native int nativeTest();

    private native int initFDService();
    private native int DestroyFDService();
    private native int setFDFeature(int contourVer);
    private native byte[] nativeExecuteFDAlgo( byte[]imagedata,int width,int height,boolean faceDetect,boolean faceContour);
    static {
        try {
            System.loadLibrary("jni_fdfeature");
            Log.i("native"," load lib success");
        } catch (UnsatisfiedLinkError e) {
            Log.d("native", e.toString());
        }
    }
}