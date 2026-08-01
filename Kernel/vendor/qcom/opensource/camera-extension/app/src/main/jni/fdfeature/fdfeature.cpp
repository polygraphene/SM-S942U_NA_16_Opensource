////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
//SPDX-License-Identifier: BSD-3-Clause-Clear
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include <jni.h>
#include <assert.h>
#include <stdlib.h>
#include <dlfcn.h>
#include "fdfeature.h"
#include <iostream>
#ifdef __ANDROID__
#include <android/log.h>
#define printf(...) __android_log_print( ANDROID_LOG_ERROR, "JNIfdfeature", __VA_ARGS__ )
#endif

#ifdef __cplusplus
extern "C"{
#endif
JNIEXPORT jint JNICALL
Java_org_codeaurora_snapcamextension_MainActivity_initFDService(JNIEnv *env, jobject thiz);
JNIEXPORT jint JNICALL
Java_org_codeaurora_snapcamextension_MainActivity_setFDFeature(JNIEnv *env, jobject thiz,jint contV) ;

JNIEXPORT jbyteArray JNICALL
Java_org_codeaurora_snapcamextension_MainActivity_nativeExecuteFDAlgo(JNIEnv *env, jobject thiz, jbyteArray imageData, jint width, jint height, jboolean faceRoi,jboolean faceContour);
JNIEXPORT jint JNICALL
Java_org_codeaurora_snapcamextension_MainActivity_nativeFDAPITest(JNIEnv *env, jobject thiz);

JNIEXPORT jint JNICALL
Java_org_codeaurora_snapcamextension_MainActivity_nativeTest(JNIEnv *env, jobject thiz);
JNIEXPORT jint JNICALL
Java_org_codeaurora_snapcamextension_MainActivity_DestroyFDService(JNIEnv *env, jobject thiz);

#ifdef __cplusplus
}
#endif

// callback from java. call it in jni
// define a global reference to hold callback instance
jobject globalCallBack;
JNIEnv *g_env;

int WrapperFunc()
{
    g_env->ExceptionClear();
    jclass callbackClass = g_env->GetObjectClass(globalCallBack);
    jmethodID callbackMethod = g_env->GetMethodID(callbackClass, "onCallback", "(Ljava/lang/String;)V");
    if (callbackMethod != nullptr)
    {
        jstring data = g_env->NewStringUTF("Hello from c++ callback!");
        g_env->CallVoidMethod(globalCallBack, callbackMethod, data);
        g_env->DeleteLocalRef(data);
    }
    if(g_env->ExceptionOccurred()){
        //panic! Light fires! The British are coming!!!
        g_env->ExceptionClear();
    }
    return 0;
}

typedef int (*CallbackFunction)();


jint JNICALL
Java_org_codeaurora_snapcamextension_MainActivity_initFDService(JNIEnv *env, jobject thiz) {
    // TODO: implement nativeGetLib()
    if (nullptr == m_pQFDSHandle) {
            printf(" start to open fd api lib");
			FDServiceEntry(m_qfdsInterface);
			//FDService fdservice;
			//fdservice.Create();
            m_pQFDSHandle = m_qfdsInterface.pCreate();
            printf("jni load lib success %s ", dlerror());
            return 0;
    }
	return 0;
}

jint JNICALL
Java_org_codeaurora_snapcamextension_MainActivity_setFDFeature(JNIEnv *env, jobject thiz,jint contVersion  ) {
    // TODO: implement nativeGetLib()
    int bufferChosen = 2;
    printf("setFDFeature  ");
    if (nullptr == m_pQFDSHandle) {
           printf("Unable to open fd api lib: %s", dlerror());
           return -1;
    }else
        {
            m_qfdsQueryData.hQFDService = m_pQFDSHandle;
            m_qfdsInterface.pQuery(m_qfdsQueryData);
            QFDSFDSolutionInfo fdSolution =  m_qfdsQueryData.solutionInfo[0];
            int bufferModeIndex = 0;
            for (int32_t i = 0; i < fdSolution.numBufferRequirementOptions; i++)
            {
                switch (fdSolution.bufferRequirements[i].format)
                {
                    case QFDSImageFormat_NV12:
                        printf("ImageRequirements index %d width %d height %d "
                               "Y stride %d scanline %d UV stride %d scanline %d",
                               i,
                               fdSolution.bufferRequirements[i].maxWidth,
                               fdSolution.bufferRequirements[i].maxHeight,
                               fdSolution.bufferRequirements[i].planeAlignment[0].stride,
                               fdSolution.bufferRequirements[i].planeAlignment[0].scanline,
                               fdSolution.bufferRequirements[i].planeAlignment[1].stride,
                               fdSolution.bufferRequirements[i].planeAlignment[1].scanline);
                        break;
                    default:
                        break;
                }
                bufferModeIndex++;
            }

            for (int32_t i = 0; i < fdSolution.numFeatures; i++)
            {
                printf("feature %d",
                       fdSolution.features[i]);
            }



            m_qfdsInitializeData.numSets = 2;
            m_qfdsInitializeData.configSets[0].setType = QFDSFeatureSetFace;
            m_qfdsInitializeData.configSets[0].faceConfigs.faceEnable           = true;
            m_qfdsInitializeData.configSets[0].faceConfigs.landmarkEnable        = true;
            m_qfdsInitializeData.configSets[0].faceConfigs.contourEnable        = true;
            m_qfdsInitializeData.configSets[0].faceConfigs.contourVersion       = QFDSFaceContourResultV3;
            m_qfdsInitializeData.configSets[0].faceConfigs.maskEnable           = true;
            m_qfdsInitializeData.configSets[0].faceConfigs.headBodyEnable       = true;
            m_qfdsInitializeData.configSets[0].faceConfigs.gazeEnable           = true;
            m_qfdsInitializeData.configSets[0].faceConfigs.blinkEnable          = true;
            m_qfdsInitializeData.configSets[0].faceConfigs.expressionEnable     = true;
            m_qfdsInitializeData.configSets[0].faceConfigs.genderEnable         = true;

            m_qfdsInitializeData.configSets[1].setType = QFDSFeatureSetPet;
            m_qfdsInitializeData.configSets[1].petConfigs.petEnable        = true;

            if(contVersion == 1){
                m_qfdsInitializeData.configSets[0].faceConfigs.contourVersion       = QFDSFaceContourResultV1;
            }else if(contVersion == 2){
                m_qfdsInitializeData.configSets[0].faceConfigs.contourVersion       = QFDSFaceContourResultV2;
            }else if(contVersion == 4){
                m_qfdsInitializeData.configSets[0].faceConfigs.contourVersion       = QFDSFaceContourResultV4;
            }
            printf("contVersion %d",contVersion);
            m_qfdsInitializeData.solutionId = 0;
            if (bufferChosen == 2)
            {
                m_FDFrameWidth    = 1280;
                m_FDFrameHeight   = 960;
                m_FDFrameStride   = 1280;
                m_FDFrameScanline = 960;
            }
            else if(bufferChosen == 0)
            {
                m_FDFrameWidth    = 640;
                m_FDFrameHeight   = 480;
                m_FDFrameStride   = 640;
                m_FDFrameScanline = 480;
            }
            else if (bufferChosen == 1)
            {
                m_FDFrameWidth    = 640;
                m_FDFrameHeight   = 360;
                m_FDFrameStride   = 640;
                m_FDFrameScanline = 480;
            }
            m_qfdsInitializeData.bufferRequirementIndex = bufferChosen;
            m_qfdsInitializeData.hQFDService = m_pQFDSHandle;
            m_qfdsInitializeData.executionMode = QFDSUsecaseNonStreaming;;
            m_qfdsInterface.pInitialize(m_qfdsInitializeData);

        m_bufferIndex = bufferChosen;
        printf(" choose buffer index %d", dlerror(), bufferChosen);
    }

    return bufferChosen;
}

jint JNICALL
Java_org_codeaurora_snapcamextension_MainActivity_DestroyFDService(JNIEnv *env, jobject thiz) {
    if(m_pQFDSHandle != nullptr){
        m_qfdsInterface.
        pDestroy(m_pQFDSHandle);
        m_pQFDSHandle = nullptr;
    }
    m_bufferIndex     = 0;
    m_FDFrameWidth    = 0;
    m_FDFrameHeight   = 0;
    m_FDFrameStride   = 0;
    m_FDFrameScanline = 0;
    printf("Destroy the fd interface");
    return 0;
}

 jint JNICALL
Java_org_codeaurora_snapcamextension_MainActivity_nativeFDAPITest(JNIEnv *env, jobject thiz) {
    // TODO: implement nativeFDAPITest()
    int test_value = 0;

    // call it from symbol which link to jni lib

    // callback
    // Find the callback method ID
    if (globalCallBack != nullptr) {
        // Invoke the callback method
        jclass callbackClass = env->GetObjectClass(globalCallBack);
        jmethodID callbackMethod = env->GetMethodID(callbackClass, "onCallback", "(Ljava/lang/String;)V");
        printf("globalCallBack onCallback");
        if (callbackMethod != nullptr)
        {
            jstring data = env->NewStringUTF("Hello from native code jni! call QyeryFDLib");
            env->CallVoidMethod(globalCallBack, callbackMethod, data);
            env->DeleteLocalRef(data);
        }
    }

    return test_value;
}


jobject JNICALL
Java_rg_codeaurora_snapcamextension_MainActivity_nativeQueryFDLib(JNIEnv *env, jobject thiz) {
    // TODO: implement nativeQueryFDLib()
    jclass arrayListClass = (*env).FindClass("java/util/ArrayList");
    jmethodID  arrayListConstructor = (*env).GetMethodID(arrayListClass, "<init>", "()V");
    jobject arrayListObject = (*env).NewObject(arrayListClass,arrayListConstructor);
    jmethodID arrayListAddMethod = (*env).GetMethodID(arrayListClass,"add","(Ljava/lang/Object;)Z");

    const char* str1 = "hello";
    const char* str2 = "world";
    jstring jstr1 = (*env).NewStringUTF(str1);
    jstring jstr2 = (*env).NewStringUTF(str2);
    (*env).CallBooleanMethod(arrayListObject,arrayListAddMethod,jstr1);
    (*env).CallBooleanMethod(arrayListObject,arrayListAddMethod,jstr2);

    return arrayListObject;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// QFDSUtils::DumpFDInputImage
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
void DumpFDInputImage(
        uint8_t* pImageBuffer,
        int32_t  imageWidth,
        int32_t  imageHeight,
        int32_t  stride,
        int32_t  scanline,
        uint64_t requestId)
{
    char  dumpFilename[FILENAME_MAX]  = {};

    char  dumpFileDir[]        = "/sdcard/Documents";
    char  dumpFilenameSuffix[] = "YUV420NV12";
 char  PathSeparator[]      = "/";
    char  filename[]           ="fdinputimage";

    FILE* pOutputFileFD;

    uint32_t planeSize = stride * scanline;
    // Get the current time
    auto now = std::chrono::system_clock::now();

    // Convert to a time_t object (Epoch timestamp)
    long timestamp = std::chrono::system_clock::to_time_t(now);

    snprintf(dumpFilename, sizeof (dumpFilename), "%s%s%swidth%dheight%dstride%dscanline%d_[%ld].%s",
             dumpFileDir, PathSeparator, filename,imageWidth,imageHeight,stride,scanline, requestId, dumpFilenameSuffix);

    if (NULL !=  pImageBuffer)
    {
        pOutputFileFD = fopen(dumpFilename, "w+");
        if (NULL == pOutputFileFD)
        {
            printf("Can not open file %s", dumpFilename);
        }
 if (NULL != pOutputFileFD)
        {

            fwrite(pImageBuffer, planeSize + planeSize / 2, 1, pOutputFileFD);

            printf("Successfully dumped FD input image. Filename:  %s", dumpFilename);
            if (0 != fclose(pOutputFileFD))
            {
                printf( "close dump file failed");
            }
        }
        else
        {
            printf("Failed to dump FD input image %s width %d height %d stride %d scanline %d",
                   dumpFilename, imageWidth, imageHeight, stride, scanline);
        }
    }
    else
    {
        printf("FD input image is null: %p", pImageBuffer);
    }
}

jbyteArray JNICALL
Java_org_codeaurora_snapcamextension_MainActivity_nativeExecuteFDAlgo(JNIEnv *env, jobject thiz, jbyteArray imageData, jint width, jint height,
                                                                      jboolean faceRoi,jboolean faceContour) {
    // TODO: implement nativeExecuteFDAlgo()
    jboolean* isCopy = nullptr;
    jbyte * imageBuffer = env->GetByteArrayElements(imageData, isCopy);
    jbyte* pImageBuffer = reinterpret_cast<jbyte*>(imageBuffer);
    printf("call execute fd algo");
    QFDSRequest qfdsRequest = {};
    QFDSResults qfdsResults = {};
    int8_t       settingNum = 0;
    int8_t        resultsNum = 0;
    qfdsRequest.numSets = QFDSFeatureSetMax;
    qfdsRequest.settingSets[settingNum++].setType = QFDSFeatureSetFace;
    qfdsRequest.settingSets[settingNum++].setType = QFDSFeatureSetPet;
    qfdsRequest.numSets = settingNum;

    qfdsResults.numSets = QFDSFeatureSetMax;
    qfdsResults.resultSets[resultsNum++].setType = QFDSFeatureSetFace;
    qfdsResults.resultSets[resultsNum++].setType = QFDSFeatureSetPet;
    qfdsResults.numSets = settingNum;

    QFDSFrameInfo               fdFrameInfo  = {};
    QFDSFaceSettings*  pFDSettings    = NULL;
    QFDSPetSettings*   pPetSettings   = NULL;
    QFDSFaceResults*   pFDResults     = NULL;
    QFDSPetResults*    pPetResults    = NULL;

    for (int8_t i = 0; i < qfdsResults.numSets; i++)
    {
        if (QFDSFeatureSetFace == qfdsResults.resultSets[i].setType)
        {
            pFDResults     = &qfdsResults.resultSets[i].faceResults;
        }
        else if (QFDSFeatureSetPet == qfdsResults.resultSets[i].setType)
        {
            pPetResults     = &qfdsResults.resultSets[i].petResults;
        }
    }

    for (int8_t i = 0; i < qfdsRequest.numSets; i++)
    {
        if (QFDSFeatureSetFace == qfdsRequest.settingSets[i].setType)
        {
            pFDSettings     = &qfdsRequest.settingSets[i].faceSettings;
        }
        else if (QFDSFeatureSetPet == qfdsRequest.settingSets[i].setType)
        {
            pPetSettings     = &qfdsRequest.settingSets[i].petSettings;
        }
    }

    if (m_bufferIndex == 0)
    {
        m_FDFrameWidth = 640;
        m_FDFrameHeight = 480;
        m_FDFrameStride   = 640;
        m_FDFrameScanline = 480;
    }

    fdFrameInfo.requestId = m_requestID;
    fdFrameInfo.imageRotation    = 0;
    fdFrameInfo.imageInfo.format = QFDSImageFormat_NV12;
    fdFrameInfo.imageInfo.width  = m_FDFrameWidth;
    fdFrameInfo.imageInfo.height = m_FDFrameHeight;
    // Y
    fdFrameInfo.imageInfo.planes[0].pBuffer = reinterpret_cast<uint8_t*>(pImageBuffer);
    fdFrameInfo.imageInfo.planes[0].scanline = m_FDFrameScanline;
    fdFrameInfo.imageInfo.planes[0].stride   = m_FDFrameStride;
    // uv
    fdFrameInfo.imageInfo.planes[1].pBuffer = reinterpret_cast<uint8_t*>(pImageBuffer) + m_FDFrameWidth*m_FDFrameHeight;
    fdFrameInfo.imageInfo.planes[1].scanline = m_FDFrameScanline / 2;
    fdFrameInfo.imageInfo.planes[1].stride   = m_FDFrameStride;

    // create per setting
    qfdsRequest.requestId   = m_requestID;
    m_requestID = m_requestID+1;
    qfdsRequest.hQFDService = m_pQFDSHandle;
    qfdsRequest.solutionId  = m_qfdsInitializeData.solutionId;

    if ((NULL != pFDSettings) && (NULL != pFDResults))
    {
        pFDSettings->faceEnable      = faceRoi;
        pFDSettings->landmarkEnable  = false;
        pFDSettings->maskEnable      = false;
        pFDSettings->headEnable      = false;
        pFDSettings->torsoEnable     = false;
        pFDSettings->contourEnable   = faceContour;

    }

    if ((NULL != pPetSettings) && (NULL != pPetResults))
    {
        pPetSettings->petEnable =  true;
    }

    if ((NULL != m_qfdsInterface.pProcess) || (NULL != m_pQFDSHandle))
    {
        printf("nativeExecuteFDAlgo -- start to pProcess ");
        m_qfdsInterface.pProcess(qfdsRequest, fdFrameInfo, qfdsResults);
        printf("nativeExecuteFDAlgo -- end pProcess ");
    }
    else
    {
        printf("QFD service not been created");
    }

    QFDSRectangle  faceROI[10];


    // callback
    // Find the callback method ID
    if (globalCallBack != nullptr) {
        // Invoke the callback method
        jclass callbackClass = env->GetObjectClass(globalCallBack);
        jmethodID callbackMethod = env->GetMethodID(callbackClass, "onCallback", "(Ljava/lang/String;)V");
        printf("globalCallBack onCallback");
        if (callbackMethod != nullptr)
        {
            jstring data = env->NewStringUTF("Hello from native code jni! finished fd execute");
            env->CallVoidMethod(globalCallBack, callbackMethod, data);
            env->DeleteLocalRef(data);
        }
    }


    printf("end execute fd algo");
    env->ReleaseByteArrayElements(imageData, imageBuffer, JNI_COMMIT);
    pImageBuffer = nullptr;
    imageBuffer = nullptr;
    isCopy = nullptr;

    int numFaces = 0;
    if (NULL != pFDResults)
    {
        numFaces = pFDResults->numFaces;
        printf("jnidebug  numFaces %d", numFaces);
    }

    int resultLength = sizeof(QFDSResults);
    printf("jnidebug  resultLength %d", resultLength);
    jbyteArray resultByteArray = env->NewByteArray(resultLength);
    void *bytePointer = env->GetPrimitiveArrayCritical(resultByteArray,0);
    memcpy(bytePointer, &qfdsResults, resultLength);
    env->ReleasePrimitiveArrayCritical(resultByteArray,bytePointer,0);
    return resultByteArray;
}




jint JNICALL
Java_org_codeaurora_snapcamextension_MainActivity_cleanupFDServiceResources(JNIEnv *env, jobject thiz) {
    if (NULL != m_pQFDSHandle)
    {
        m_qfdsInterface.pDestroy(m_pQFDSHandle);
        m_pQFDSHandle = NULL;
        printf("destroy fd service");
		return 0;
    }
	return 0;
}

jint JNICALL Java_org_codeaurora_snapcamextension_MainActivity_nativeTest(JNIEnv *env, jobject thiz) {
    // TODO: implement nativeCallbackTest()
    // Find the callback method ID
	 printf("This is a test method");
size_t offset_1 = offsetof(QFDSResults, resultSets[0]);
size_t offset_2 = offsetof(QFDSResultSet, size);
size_t offset_3 = offsetof(QFDSFaceResults, faceInfo[0]);

size_t offset_4 = offsetof(QFDSFaceInfo, faceROI);
size_t offset_5 = offsetof(QFDSFaceROI, faceID);
size_t offset_6 = offsetof(QFDSFaceROI, rectangle);
size_t offset_7 = offsetof(QFDSRectangle, left);
size_t offset_8 = offsetof(QFDSRectangle, top);
size_t offset_9 = offsetof(QFDSRectangle, width);
size_t offset_10 = offsetof(QFDSRectangle, height);
size_t offset_11 = offsetof(QFDSFaceContour, valid);
size_t offset_12 = offsetof(QFDSFaceContour, numPointsPerFace);
size_t offset_13 = offsetof(QFDSFaceContour, points[QFDSFaceContourPointMax]);
size_t offset_14 = offsetof(QFDSFaceContour, resultVersion);
size_t offset_15 = offsetof(QFDSFaceContour, visible);
size_t offset_16 = offsetof(QFDSFaceInfo, gaze);
size_t offset_17 = offsetof(QFDSFaceResults,faceInfo[QFDSFaceCountMax]);
size_t offset_18 = offsetof(QFDSFaceResults, faceInfo[1]);
size_t offset_19 = offsetof(QFDSFaceInfo, gender);
size_t QFDSFaceInfo_size = sizeof(QFDSFaceInfo);
size_t QFDSFaceLandmark_size =  sizeof(QFDSFaceLandmark);
size_t QFDSFaceContour_size =  sizeof(QFDSFaceContour);
size_t QFDSFaceROI_size =  sizeof(QFDSFaceROI);
size_t offset_numPointsPerFace = offsetof(QFDSFaceContour,numPointsPerFace);
size_t offset_faceID = offsetof(QFDSFaceContour,faceID);
size_t offset_points = offsetof(QFDSFaceContour,    points);
size_t offset_visible = offsetof(QFDSFaceContour,    visible);
size_t offset_faceangle = offsetof(QFDSFaceAngle,    roll);
printf("offset_1 is %d,offset_2 is %d,offset_3 is %d,offset_4 is %d,offset_5 is %d,offset_6 is %d,offset_7 is %d,offset_8 is %d"
       ",offset_9 is %d,offset_10 is %d,offset_11 is %d,offset_12 is %d,offset_13 is %d,offset_14 is %d,offset_15 is %d,offset_16 is %d"
       ",offset_17 is %d,offset_18 is %d,offset_19 is %d,QFDSFaceInfo_size is %d,QFDSFaceLandmark size is %d,QFDSFaceContour_size is %d"
       "QFDSFaceROI_size is %d,numPointsPerFace is %d,points is %d,visible is %d,faceangle is %d",
       offset_1,offset_2,offset_3,offset_4,offset_5,offset_6,offset_7,offset_8,offset_9,offset_10,
       offset_11,offset_12,offset_13,offset_14,offset_15,offset_16,offset_17,offset_18,offset_19,
       QFDSFaceInfo_size,QFDSFaceLandmark_size,QFDSFaceContour_size,QFDSFaceROI_size,offset_numPointsPerFace,offset_points,
       offset_visible,offset_faceangle);

    return 0;
}



