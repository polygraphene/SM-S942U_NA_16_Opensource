/*
    Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
    SPDX-License-Identifier: BSD-3-Clause-Clear
*/
package org.codeaurora.snapcamextension;

import android.annotation.SuppressLint;
import android.app.AlertDialog;
import android.content.DialogInterface;
import android.graphics.Color;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import android.widget.TextView;

import android.support.v7.widget.RecyclerView;
import android.util.Log;

import java.util.List;

public class ControlAdapter extends RecyclerView.Adapter<ControlAdapter.ViewHolder> {
    private String[] mControlList;
    private int mSelectedPos = -1;
    private OnItemClickListener mOnItemClickListener;
    private String TAG = "snapExt_ControlAdapter";
    private MainActivity mActivity;
    private SettingsManager mSettingsManager;
    private static final int BLUE = 0xff4693fb;

    public ControlAdapter(String[] list, MainActivity activity) {
        this.mControlList = list;
        mActivity = activity;
        mSettingsManager = mActivity.getSettingsManager();
    }
    public void setOnItemClickListener(OnItemClickListener listener) {
        this.mOnItemClickListener = listener;
    }

    @Override
    public ViewHolder onCreateViewHolder(ViewGroup parent, int viewType) {
        View view = LayoutInflater.from(parent.getContext()).inflate(R.layout.control_item,
                parent, false);
        ViewHolder viewHolder = new ViewHolder(view);
        return viewHolder;
    }

    @SuppressLint("ResourceAsColor")
    @Override
    public void onBindViewHolder(ViewHolder holder, @SuppressLint("RecyclerView") int position) {
        holder.mControlText.setText(mControlList[position]);
        holder.mControlText.setSelected(mSelectedPos == position);
        String value = mSettingsManager.getPositionValue(position);
        if (value.equals("0")) {
            holder.mControlText.setTextColor(Color.WHITE);
        } else {
            holder.mControlText.setTextColor(BLUE);
        }
        if(position == 1){
            String contv =mSettingsManager.getKeyValue(mSettingsManager.KEY_FACIAL_CONTOUR);
            switch (contv) {
                case "0":
                    holder.mControlText.setText("FacePoint");
                    break;
                case "1":
                    holder.mControlText.setText("ContourV1");
                    break;
                case "2":
                    holder.mControlText.setText("ContourV2");
                    break;
                case "3":
                    holder.mControlText.setText("ContourV3");
                    break;
                case "4":
                    holder.mControlText.setText("ContourV4");
                    break;
            }

        }


        holder.mControlText.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                if (mOnItemClickListener.onItemClick(position) >= 0) {
                    mSelectedPos = position;
                    notifyDataSetChanged();
                    if(position == 1){
                        String key =mSettingsManager.KEY_FACIAL_CONTOUR;
                        AlertDialog.Builder builder = new AlertDialog.Builder(mActivity);
                        builder.setTitle("FaceContour Version");
                        builder.setItems(new CharSequence[]{"V1", "V2","V3","V4","Disable"}, new DialogInterface.OnClickListener() {
                            @Override
                            public void onClick(DialogInterface dialog, int which) {
                                switch (which) {
                                    case 0:
                                        holder.mControlText.setText("ContourV1");
                                        mSettingsManager.setKeyValue(key,"1");
                                        holder.mControlText.setTextColor(BLUE);
                                        break;
                                    case 1:
                                        holder.mControlText.setText("ContourV2");
                                        mSettingsManager.setKeyValue(key,"2");
                                        holder.mControlText.setTextColor(BLUE);
                                        break;
                                    case 2:
                                        holder.mControlText.setText("ContourV3");
                                        mSettingsManager.setKeyValue(key,"3");
                                        holder.mControlText.setTextColor(BLUE);
                                        break;
                                    case 3:
                                        holder.mControlText.setText("ContourV4");
                                        mSettingsManager.setKeyValue(key,"4");
                                        holder.mControlText.setTextColor(BLUE);
                                        break;
                                    case 4:
                                        holder.mControlText.setText("FacePoint");
                                        mSettingsManager.setKeyValue(key,"0");
                                        holder.mControlText.setTextColor(Color.WHITE);
                                        break;
                                }
                                mActivity.updateFDFeature();
                            }
                        });
                        AlertDialog dialog = builder.create();
                        dialog.show();
                    }
                }
            }
        });
    }

    @Override
    public int getItemCount() {
        return mControlList.length;
    }

    public interface OnItemClickListener {
        int onItemClick(int mode);
    }

    public void setSelectedPosition(int position) {
        mSelectedPos = position;
        notifyDataSetChanged();
    }

    class ViewHolder extends RecyclerView.ViewHolder{

        protected TextView mControlText;

        public ViewHolder(View itemView) {
            super(itemView);
            mControlText = (TextView) itemView.findViewById(R.id.control_text);
        }
    }
}

