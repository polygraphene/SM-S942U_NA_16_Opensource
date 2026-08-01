// NOWHINE NC009 <- The QFD Service interface and CamX operate independently
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Copyright (c) 2024 Qualcomm Innovation Center, Inc. All rights reserved.
//SPDX-License-Identifier: BSD-3-Clause-Clear
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// @file  qfdserviceinterface.h
/// @brief Qualcomm Face Detection Service Interface
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#ifndef QFDSERVICEINTERFACE_H
#define QFDSERVICEINTERFACE_H

#pragma once

// NOWHINE FILE GR017:  Bool needed by QFDS interface
// NOWHINE FILE NC004c: QFDS interface is outside of camx namespace and not prefixed with Camx/CSL/Chi/CHX/CDK

#include <stdint.h>

/// The status returned from functions
typedef int32_t QFDSStatus;

static const QFDSStatus FDStatusSuccess           = 0;    ///< Operation was successful
static const QFDSStatus FDStatusEFailed           = 1;    ///< Operation encountered unspecified error
static const QFDSStatus FDStatusEUnsupported      = 2;    ///< Operation is not supported
static const QFDSStatus FDStatusEInvalidState     = 3;    ///< Invalid state
static const QFDSStatus FDStatusEInvalidArg       = 4;    ///< Invalid argument
static const QFDSStatus FDStatusEInvalidPointer   = 5;    ///< Invalid memory pointer
static const QFDSStatus FDStatusENoSuch           = 6;    ///< No such item exists or is valid
static const QFDSStatus FDStatusEOutOfBounds      = 7;    ///< Out of bounds
static const QFDSStatus FDStatusENoMemory         = 8;    ///< Out of memory
static const QFDSStatus FDStatusETimeout          = 9;    ///< Operation timed out
static const QFDSStatus FDStatusENoMore           = 10;   ///< No more items available
static const QFDSStatus FDStatusENeedMore         = 11;   ///< Operation requires more
static const QFDSStatus FDStatusEExists           = 12;   ///< Item exists
static const QFDSStatus FDStatusEPrivLevel        = 13;   ///< Privileges are insufficient for requested operation
static const QFDSStatus FDStatusEResource         = 14;   ///< Resources are insufficient for requested operation
static const QFDSStatus FDStatusEUnableToLoad     = 15;   ///< Unable to load library/object
static const QFDSStatus FDStatusEInProgress       = 16;   ///< Operation is already in progress
static const QFDSStatus FDStatusETryAgain         = 17;   ///< Could not complete request; try again
static const QFDSStatus FDStatusEBusy             = 18;   ///< Device or resource busy
static const QFDSStatus FDStatusEReentered        = 19;   ///< Non re-entrant API re-entered
static const QFDSStatus FDStatusEReadOnly         = 20;   ///< Cannot change read-only object or parameter
static const QFDSStatus FDStatusEOverflow         = 21;   ///< Value too large for defined data type
static const QFDSStatus FDStatusEOutOfDomain      = 22;   ///< Math argument or result out of domain
static const QFDSStatus FDStatusEInterrupted      = 23;   ///< Waitable call is interrupted
static const QFDSStatus FDStatusEWouldBlock       = 24;   ///< Operation would block
static const QFDSStatus FDStatusETooManyUsers     = 25;   ///< Too many users
static const QFDSStatus FDStatusENotImplemented   = 26;   ///< Function or method is not implemented
static const QFDSStatus FDStatusEDisabled         = 27;   ///< Feature disabled (by an override for example)
static const QFDSStatus FDStatusECancelledRequest = 28;   ///< Flush in progress or bind import failure
static const QFDSStatus FDStatusECoreNullMetadata = 29;   ///< Metadata is null
static const QFDSStatus FDStatusEInducedError     = 30;   ///< Induced error using error inducement framework
static const QFDSStatus FDStatusEFenceGroupError  = 31;   ///< Composite fence group configure incorrect
static const QFDSStatus FDStatusECSLStreamOn      = 32;   ///< Error Streaming CSL On
static const QFDSStatus FDStatusEAlreadyCompleted = 33;   ///< Error indicating the request is already completed
static const QFDSStatus FDStatusEOEMStatus1       = 34;   ///< Error used by OEMs for customizations
static const QFDSStatus FDStatusEOEMStatus2       = 35;   ///< Error used by OEMs for customizations
static const QFDSStatus FDStatusEOEMStatus3       = 36;   ///< Error used by OEMs for customizations
static const QFDSStatus FDStatusEProviderNotExist = 37;   ///< No such provider exists

static const QFDSStatus FDStatusMax = 255;

// QFD extended error codes (Starts from 2304)
static const QFDSStatus FDStatusExtBase                        = (FDStatusMax + 1) * 9;
static const QFDSStatus FDStatusExtBITMLInitFailure            = FDStatusExtBase + 32;
static const QFDSStatus FDStatusExtBITMLRegistrationInProgress = FDStatusExtBase + 33;
static const QFDSStatus FDStatusExtBITMLRegistrationFailure    = FDStatusExtBase + 34;
static const QFDSStatus FDStatusExtBITMLSSRRecovering          = FDStatusExtBase + 35;
static const QFDSStatus FDStatusExtBITMLSSRRecoverFailure      = FDStatusExtBase + 36;

static const QFDSStatus FDStatusExtBITMLNetworkNotPrepared     = FDStatusExtBase + 40;
static const QFDSStatus FDStatusExtBITMLInvalidTensorSize      = FDStatusExtBase + 41;
static const QFDSStatus FDStatusExtBITMLInvalidTensorBuf       = FDStatusExtBase + 42;
static const QFDSStatus FDStatusExtBITMLNetworkFailure         = FDStatusExtBase + 43;
static const QFDSStatus FDStatusExtBITMLSSR                    = FDStatusExtBase + 44;
static const QFDSStatus FDStatusExtBITMLInvalidPickleFile      = FDStatusExtBase + 45;
static const QFDSStatus FDStatusExtBITMLMemAllocFailure        = FDStatusExtBase + 46;
static const QFDSStatus FDStatusExtBITMLInvalidName            = FDStatusExtBase + 47;
static const QFDSStatus FDStatusExtBITMLInvalidClientID        = FDStatusExtBase + 48;
static const QFDSStatus FDStatusExtBITMLInvalidNetworkID       = FDStatusExtBase + 49;
static const QFDSStatus FDStatusExtBITMLStateError             = FDStatusExtBase + 50;
static const QFDSStatus FDStatusExtBITMLFailure                = FDStatusExtBase + 51;
static const QFDSStatus FDStatusExtBITMLInvalidFrameInfo       = FDStatusExtBase + 52;
static const QFDSStatus FDStatusExtBITMLUnsigedPDUnsupport     = FDStatusExtBase + 53;
static const QFDSStatus FDStatusExtBITMLNSPStatusFatal         = FDStatusExtBase + 54;
static const QFDSStatus FDStatusExtBITMLVtcmAcquireFailure     = FDStatusExtBase + 55;
static const QFDSStatus FDStatusExtBITMLHMXAcquireFailure      = FDStatusExtBase + 56;
static const QFDSStatus FDStatusExtBITMLHMXPowerFailure        = FDStatusExtBase + 57;

#if defined(__GNUC__)
#define QFDS_VISIBILITY_PUBLIC __attribute__ ((visibility ("default")))
#define QFDS_VISIBILITY_LOCAL  __attribute__ ((visibility ("hidden")))
#else
#define QFDS_VISIBILITY_PUBLIC __declspec(dllexport)
#define QFDS_VISIBILITY_LOCAL
#endif // defined(__GNUC__)

typedef void* QFDSHandle; ///< FD Service handle

static const int32_t QFDSInvalidValue            = INT32_MIN; ///< Invalid value
static const int32_t QFDSFileNameStringLengthMax = 100;       ///< Maximum length of file name used in QFD service

static const int32_t  QFDSFaceCountMax         = 10;  ///< Maximum number of faces or humans that the interface may return
static const int32_t  QFDSPetCountMax          = 10;  ///< Maximum number of pets that the interface may return
static const int32_t  QFDSFaceContourPointMax  = 300; ///< Maximum number of face contour points

static const uint32_t  QFDSFDSolutionMax        = 2;   ///< Maximum number of FD solutions
static const uint32_t  QFDSBufferRequirementMax = 10;  ///< Maximum number of input image buffer requirement options
                                                      ///  that the underlying FD solution can support.
static const uint32_t  QFDSFeaturesMax          = 20;  ///< Maximum number of features supported
static const uint32_t  QFDSImagePlaneMax        = 4;   ///< Maximum number of planes for all formats.

/// @brief FD service image format type
enum QFDSImageFormat
{
    QFDSImageFormat_NV12    = 0,  ///< NV12 image format type
    QFDSImageFormat_NV21,         ///< NV21 image format type
};

/// @brief Face landmark point indices.
enum QFDSFaceLandmarkPointIndex
{
    QFDSFaceLandmarkPointLeftEye = 0,  ///< Index of left eye's point
    QFDSFaceLandmarkPointRightEye,     ///< Index of right eye's point
    QFDSFaceLandmarkPointNose,         ///< Index of mouth nose's point
    QFDSFaceLandmarkPointMouthLeft,    ///< Index of mouth left's point
    QFDSFaceLandmarkPointMouthRight,   ///< Index of mouth right's point
    QFDSFaceLandmarkPointMouthCenter,  ///< Index of mouth center's point
    QFDSFaceLandmarkPointMax,          ///< Maximum number of face landmark points
};

/// @brief Pet face landmark point indices.
enum QFDSPetFaceLandmarkPointIndex
{
    QFDSPetFaceLandmarkPointLeftEye = 0,  ///< Index of left pet eye point
    QFDSPetFaceLandmarkPointRightEye,     ///< Index of right pet eye point
    QFDSPetFaceLandmarkPointNose,         ///< Index of nose pet eye point
    QFDSPetFaceLandmarkPointMax,          ///< Maximum number of pet landmark points
};

/// @brief Processing mode
enum QFDSProcessMode
{
    QFDSProcessModeDefault = 0,  ///< Default process mode
    QFDSProcessModeLowPower,     ///< Low power process mode
    QFDSProcessModeCustom,       ///< Custom process mode
    QFDSProcessModeMax           ///< Maximum number of process modes
};

/// @brief Secure type
enum QFDSSecureMode
{
    QFDSSecureModeNonSecure = 0, ///< Secure process mode
    QFDSSecureModeSecure,        ///< Non secure process mode
    QFDSSecureModeMax            ///< Maximum number of secure process mode
};

/// @brief enumerates the execution mode of FD Engine
enum QFDSExecutionMode
{
    QFDSUsecaseStreaming = 0,    ///< Streaming type run, with temporal information available
    QFDSUsecaseNonStreaming      ///< Non-Streaming type run, with no temporal information
};

/// @brief Version numbers of the contour results.
enum QFDSContourResultVersion
{
    QFDSFaceContourResultVersionUnknown = -1, ///< Face contour result point set version unknown
    QFDSFaceContourResultDefault        = 0,  ///< Face contour result point set Version default
    QFDSFaceContourResultV1             = 1,  ///< Face contour result point set Version 1
    QFDSFaceContourResultV2,                  ///< Face contour result point set Version 2
    QFDSFaceContourResultV3,                  ///< Face contour result point set Version 3
    QFDSFaceContourResultV4,                  ///< Face contour result point set Version 4
    QFDSFaceContourResultVersionMax           ///< Maximum number of face contour result versions
};

/// @brief Feature set types
enum QFDSFeatureSetType
{
    QFDSFeatureSetFace  = 0, ///< Face (human) feature set type.
    QFDSFeatureSetPet   = 1, ///< Pet feature set type.
    QFDSFeatureSetMax,       ///< Maximum number of feature set
};

/// @brief The supported face (human) and pet detection features
enum QFDSFeature
{
    QFDSFeatureFaceROI = 0,     ///< Face ROI
    QFDSFeatureFaceLandmark,    ///< Face landmark
    QFDSFeatureFaceContour,     ///< Face contour
    QFDSFeatureFaceAngle,       ///< Precise face angle.
    QFDSFeatureBlink,           ///< Face blink
    QFDSFeatureGaze,            ///< Eye gaze direction
    QFDSFeatureFaceMask,        ///< Face mask ROI
    QFDSFeatureUpperBody,       ///< Head and torso detetcion
    QFDSFeatureExpression,      ///< Face expression
    QFDSFeatureGender,          ///< Gender detection
    QFDSFeaturePet,             ///< Pet detection
    QFDSFeatureMax              ///< Maximum supported features
};

/// @brief Point coordinates
struct QFDSPoint
{
    int32_t x;  ///< X coordinate of the point.
    int32_t y;  ///< Y coordinate of the point.
};

/// @brief ROI top-left point coordinate and dimension.
struct QFDSRectangle
{
    int32_t    left;   ///< X coordinate of the top-left point.
    int32_t    top;    ///< Y coordinate of the top-left point.
    uint32_t   width;  ///< Width of the face ROI rectangle.
    uint32_t   height; ///< Height of the face ROI rectangle.
};

/// @brief Face ROI information
struct QFDSFaceROI
{
    bool            valid;        ///< Face roi result is valid or not
                                  ///
                                  ///  @valuesbul
                                  ///  - 0 -- Not valid
                                  ///  - 1 -- Valid @tablebulletend
    int32_t         faceID;       ///< Face ID.
    int32_t         confidence;   ///< Confidence of the face ROI
    QFDSRectangle   rectangle;    ///< Rectangle bound of the ROI
    int32_t         roll;         ///< Estimation of face roll angle (QFDSInvalidValue for invalid)
    int32_t         yaw;          ///< Estimation of face yaw angle (QFDSInvalidValue for invalid).
    int32_t         pitch;        ///< Estimation of face pitch angle (QFDSInvalidValue for invalid).
};

/// @brief Face landmark information
struct QFDSFaceLandmark
{
    bool       valid;                               ///< Face landmark result is valid or not
                                                    ///
                                                    ///  @valuesbul
                                                    ///  - 0 -- invalid.
                                                    ///  - 1 -- valid. @tablebulletend
    int32_t    faceID;                              ///< Face ID.
    QFDSPoint  points[QFDSFaceLandmarkPointMax];    ///< Array of face landmark points
};

/// @brief Information about the precise face angle.
struct QFDSFaceAngle
{
    bool    valid;  ///< Face angle result is valid or not.
                    ///
                    ///  @valuesbul
                    ///  - 0 -- invalid.
                    ///  - 1 -- valid. @tablebulletend
    int32_t faceID; ///< Face ID.
    int32_t roll;   ///< Roll angle of the face
                    ///
                    ///  @values -180 through 179, where a positive value means the face is
                    ///  rotated clockwise in plane.
    int32_t yaw;    ///< Yaw angle (left-right direction) of the face
                    ///
                    ///  @values -180 through 179, where a positive value means the face is
                    ///  facing right.
    int32_t pitch;  ///< Pitch angle (up-down direction) of the face
                    ///
                    ///  @values -180 through 179, where a positive value means the face is
                    ///  in the upward direction
};

/// @brief ROI data with ID and confidence information
struct QFDSCommonROI
{
    bool            valid;      ///< Common ROI data is valid or not.
                                ///
                                ///  @valuesbul
                                ///  - 0 -- invalid.
                                ///  - 1 -- valid. @tablebulletend
    int32_t         id;         ///< ID of the ROI data.
    int32_t         confidence; ///< Confidence of the face ROI (-1 for unknown or invalid).
    QFDSRectangle   rectangle;  ///< Rectangle bound of the ROI
};

/// @brief Eye gaze direction information
struct QFDSGaze
{
    bool      valid;      ///< Eye gaze result is valid or not.
                          ///
                          ///  @valuesbul
                          ///  - 0 -- invalid.
                          ///  - 1 -- valid. @tablebulletend
    int32_t   faceID;     ///< Face ID.
    int32_t   leftRight;  ///< The left-right gaze direction.
                          ///  Positive value indicates direction is towards the right side
                          ///
                          ///  @values Range: -90 to 90. The direction is relative to the image plane.
    int32_t   upDown;     ///< The up/down gaze direction.
                          ///  Positive value indicates direction is towards the up side
                          ///
                          ///  @values Range: -90 to 90. The direction is relative to the image plane.
    uint32_t  confidence; ///< Confidence level of gaze detection.
                          ///
                          ///  @values Range: 0 to 1000. A higher value signifies greater confidence.
};

/// @brief Eye blink direction information
struct QFDSBlink
{
    bool    valid;          ///< Eye blink result data is valid or not.
                            ///
                            ///  @valuesbul
                            ///  - 0 -- invalid.
                            ///  - 1 -- valid. @tablebulletend
    int32_t faceID;         ///< Face ID.
    bool    blinkDetected;  ///< Blink of one or both eyes has been detected
                            ///
                            ///  @valuesbul
                            ///  - 0 -- FALSE
                            ///  - 1 -- TRUE (blink detected) @tablebulletend
    int32_t leftBlink;      ///< Blink degree of the left eye.
                            ///
                            ///  @values Range: 1 to 1000
                            ///  - A value closer to 1 signifies a more open eye.
                            ///  - A value closer to 1000 signifies a more closed eye. @tablebulletend
    int32_t rightBlink;     ///< Blink degree of the right eye.
                            ///
                            ///  @valuesbul Range: 1 to 1000
                            ///  - A value closer to 1 signifies a more open eye.
                            ///  - A value closer to 1000 signifies a more closed eye. @tablebulletend
};

/// @brief Information for face contour points.
struct QFDSFaceContour
{
    bool                     valid;                            ///< Face contour data is vaild or not.
    int32_t                  faceID;                           ///< Face ID.
    QFDSContourResultVersion resultVersion;                    ///< Contour result version
    int32_t                  numPointsPerFace;                 ///< Number of points per face
    QFDSPoint                points[QFDSFaceContourPointMax];  ///< Array of face contour points
    int8_t                   visible[QFDSFaceContourPointMax]; ///< Array of contour visibility indicators (one per face point)
};

/// @brief Face expressions index.
enum QFDSExpressionIndex
{
    QFDSExpressionUncertain = 0,///< Expression is ambiguous.
    QFDSExpressionSurprise,     ///< Expression surprise.
    QFDSExpressionFear,         ///< Expression fear.
    QFDSExpressionDisgust,      ///< Expression disgust.
    QFDSExpressionHappiness,    ///< Expression happiness.
    QFDSExpressionSad,          ///< Expression sad.
    QFDSExpressionAnger,        ///< Expression anger.
    QFDSExpressionNeutral,      ///< Expression neutral.
    QFDSExpressionCount         ///< Maximum number of expressions.
};

/// @brief Face expression information
struct QFDSFaceExpression
{
    bool                valid;                            ///< Face expression result is valid or not.
                                                          ///
                                                          ///  @valuesbul
                                                          ///  - 0 -- Not valid
                                                          ///  - 1 -- Valid @tablebulletend

    int32_t             faceID;                           ///< Face ID.
    QFDSExpressionIndex dominant;                         ///< Expression that best describes the face.
    uint32_t            confidences[QFDSExpressionCount]; ///< Array of confidences for all expressions.
                                                          ///
                                                          ///  Range: [0, 1000]
};

/// @brief Face gender index
enum QFDSGenderIndex
{
    QFDSGenderUncertain = 0,  ///< Gender is ambiguous.
    QFDSGenderFemale,         ///< Gender female.
    QFDSGenderMale,           ///< Gender male.
    QFDSGenderCount           ///< Max gender count.
};

/// @brief Face gender information
struct QFDSGender
{
    bool             valid;                         ///< Face gender result is valid or not
                                                    ///
                                                    ///  @valuesbul
                                                    ///  - 0 -- Not valid
                                                    ///  - 1 -- Valid @tablebulletend

    int32_t          faceID;                        ///< Face ID.
    QFDSGenderIndex  dominant;                      ///< Gender that best describes the face
    uint32_t         confidences[QFDSGenderCount];  ///< Array of confidences for all genders.
                                                    ///
                                                    ///  Range: [0, 1000]
};

/// @brief Face skin tone index.
enum QFDSSkinToneIndex
{
    QFDSSkinToneUncertain = 0,  ///< SkinTone is ambiguous
    QFDSSkinToneBrown,          ///< Brown Skin tone
    QFDSSkinToneDark,           ///< Dark Skin tone
    QFDSSkinToneLightBrown,     ///< Light Brown Skin tone
    QFDSSkinToneWhite,          ///< White Skin tone
    QFDSSkinToneCount           ///< Max Skin Tone
};

/// @brief Conatins information on the skin tone of a face.
struct QFDSFaceSkinTone
{
    bool              valid;                                    ///< Face age result is valid or not
                                                                ///
                                                                ///  @valuesbul
                                                                ///  - 0 -- Not valid
                                                                ///  - 1 -- Valid @tablebulletend
    int32_t           faceID;                                   ///< Face ID.
    QFDSSkinToneIndex estimatedSkinTone;                        ///< Estimated skin tone with the
                                                                ///  highest confidence
    uint32_t          confidences[QFDSSkinToneCount];   ///< Array of confidences for all skin tone
};

/// @brief Image plane alignment information
struct QFDSPlaneAlignment
{
    uint32_t stride;    ///< Stride alignment
    uint32_t scanline;  ///< Scanline alignment
};

/// @brief  QFDS requirements about input buffer dimension and format.
struct QFDSBufferRequirement
{
    QFDSImageFormat     format;                            ///< Image format
    uint32_t            maxWidth;                          ///< Max width of image
    uint32_t            maxHeight;                         ///< Max height of image
    uint32_t            numPlanes;                         ///< Number of planes
    QFDSPlaneAlignment  planeAlignment[QFDSImagePlaneMax]; ///< Array of alignment per plane
};

/// @brief Image plane
struct QFDSImagePlane
{
    uint8_t*  pBuffer;   ///< Plane buffer location
    uint32_t  stride;    ///< Stride of image plane
    uint32_t  scanline;  ///< Scanline of image plane
};

/// @brief Image information
struct QFDSImageInfo
{
    QFDSImageFormat    format;                     ///< format
    uint32_t           width;                      ///< Image width
    uint32_t           height;                     ///< Image height
    uint32_t           planeCount;                 ///< Number of planes
    QFDSImagePlane     planes[QFDSImagePlaneMax];  ///< Plane information
};

/// @brief  QFDS input image info
struct QFDSFrameInfo
{
    uint64_t           requestId;        ///< Request ID of current frame
    int32_t            imageRotation;    ///< Image rotation degree
    QFDSImageInfo      imageInfo;        ///< Image buffer information
};

/// @brief  QFD service solution information
struct QFDSFDSolutionInfo
{
    int32_t               solutionId;                                   ///< Solution ID (ID 0 for the default solution)
    int32_t               numBufferRequirementOptions;                  ///< Number of buffer requirement options
    QFDSBufferRequirement bufferRequirements[QFDSBufferRequirementMax]; ///< Buffer requirement options
    int32_t               numFeatures;                                  ///< The number of supported features
    QFDSFeature           features[QFDSFeaturesMax];                    ///< The list of supported features
};

/// @brief QFD service query data
struct QFDSQueryData
{
    QFDSHandle         hQFDService;                       ///< Handle to the QFD Service instance
    int32_t            numSolutions;                      ///< Number of FD solutions
    QFDSFDSolutionInfo solutionInfo[QFDSFDSolutionMax];   ///< List of solution information
};

/// @brief QFD service config of face detetction
struct QFDSFaceConfigs
{
    bool                     faceEnable;        ///< To initialize Face Detection or not
    bool                     landmarkEnable;    ///< To initialize Face Landmark Detection or not
    bool                     contourEnable;     ///< To initialize Face Contour Detection or not
    QFDSContourResultVersion contourVersion;    ///< Version of FD FL
    bool                     maskEnable;        ///< To initialize Face Mask Detection or not
    bool                     headBodyEnable;    ///< To initialize Head and Body Detection or not
    bool                     gazeEnable;        ///< To initialize Gaze Detection or not
    bool                     blinkEnable;       ///< To initialize Blink Detection or not
    bool                     expressionEnable;  ///< To initialize Face Expression
    bool                     genderEnable;      ///< To initialize Gender Detection or not
    bool                     skinToneEnable;    ///< To initialize skin tone or not
};

/// @brief QFD service config of pet detetction
struct QFDSPetConfigs
{
    bool  petEnable;   ///< To initialize Pet Detection or not
};

/// @brief QFD service config information
struct QFDSConfigSet
{
    QFDSFeatureSetType  setType;     ///< The feature set type
    int32_t             size;        ///< Size of the structure
    union
    {
        QFDSFaceConfigs faceConfigs; ///< Configurations of human detection features
        QFDSPetConfigs  petConfigs;  ///< Configurations of pet detection features
    };
};

/// @brief QFD service initialize data
struct QFDSInitializeData
{
    QFDSHandle        hQFDService;                   ///< Handle of the QFD Service instance
    int32_t           solutionId;                    ///< ID of the selected FD solution
    int32_t           bufferRequirementIndex;        ///< Index of the selected buffer requirement
    QFDSProcessMode   processMode;                   ///< QFDS processing mode.
    QFDSSecureMode    secureMode;                    ///< QFDS secure mode.
    QFDSExecutionMode executionMode;                 ///< QFDS execution mode.
    bool              stabilizeEnable;               ///< To enable ROI stabilization or not
    bool              dynamicFPSEnable;              ///< To enable FD Dynamic FPS Control or not
    int32_t           numSets;                       ///< Number of the feature set(s)
    QFDSConfigSet     configSets[QFDSFeatureSetMax]; ///< Configuration list of the feature set(s)
};

/// @brief QFD service face setting
struct QFDSFaceSettings
{
    bool   faceEnable;         ///< FD feature enable / disable
    bool   landmarkEnable;     ///< Landmark feature enable / disable
    bool   contourEnable;      ///< Contour feature enable / disable
    bool   maskEnable;         ///< Face mask feature enable / disable
    bool   headEnable;         ///< Head body feature enable / disable
    bool   torsoEnable;        ///< Torso feature enable / disable
    bool   gazeEnable;         ///< Gaze feature enable / disable
    bool   blinkEnable;        ///< Blink feature enable / disable
    bool   expressionEnable;   ///< Expression feature enable / disable
    bool   genderEnable;       ///< Gender Feature enable / disable
    bool   skinToneEnable;     ///< Skin tone Feature enable / disable
};

/// @brief QFD service pet setting
struct QFDSPetSettings
{
    bool   petEnable;  ///< Pet Feature enable / disable
};

/// @brief QFD service setting
struct QFDSSettingSet
{
    QFDSFeatureSetType  setType;       ///< The feature set type
    int32_t             size;          ///< Size of the structure
    union
    {
        QFDSFaceSettings faceSettings; ///< Settings of human detection features
        QFDSPetSettings  petSettings;  ///< Settings of pet detection features
    };
};

/// @brief QFD service request structure
struct QFDSRequest
{
    QFDSHandle      hQFDService;                    ///< Handle of the QFD Service instance
    uint64_t        requestId;                      ///< Request ID of current frame
    int32_t         solutionId;                     ///< ID of the selected solution to run the processing
    int32_t         numSets;                        ///< Number of the setting set(s)
    QFDSSettingSet  settingSets[QFDSFeatureSetMax]; ///< Setting list of the features set(s)
};

/// @brief QFD service face result information
struct QFDSFaceInfo
{
    int32_t             faceID;           ///< Face ID
    QFDSFaceROI         faceROI;          ///< Face ROIs and basic face information
    QFDSFaceLandmark    faceLandmark;     ///< Face landmark information
    QFDSFaceContour     faceContour;      ///< Face contour information
    QFDSFaceAngle       faceAngle;        ///< Face angle information
    QFDSCommonROI       faceMaskROI;      ///< Face mask information
    QFDSCommonROI       headROI;          ///< Head ROI.
    QFDSCommonROI       torsoROI;         ///< Torso ROI.
    QFDSGaze            gaze;             ///< Eye gaze information
    QFDSBlink           blink;            ///< Eye blink information
    QFDSFaceExpression  faceExpression;   ///< Face expression information
    QFDSGender          gender;           ///< Gender information
    QFDSFaceSkinTone    skinTone;         ///< Information about skin tone of a face.
};

/// @brief Information for pet sparse landmark points.
struct QFDSPetFaceLandmark
{
    bool      valid;                                ///< Sparse landmark result is valid or not
    int32_t   id;                                   ///< Pet ID.
    QFDSPoint points[QFDSPetFaceLandmarkPointMax];  ///< Array of pet sparse landmark points.
};

/// @brief Pet information
struct QFDSPetInfo
{
    QFDSCommonROI        headROI;  ///< Pet head ROI information
    QFDSCommonROI        bodyROI;  ///< Pet full body ROI information
    QFDSPetFaceLandmark  landmark; ///< Pet face landmark information
};

/// @brief Face results
struct QFDSFaceResults
{
    uint32_t      numFaces;                   ///< Number of the detected faces and humans
    QFDSFaceInfo  faceInfo[QFDSFaceCountMax]; ///< Human and human face information
};

/// @brief Pet results
struct QFDSPetResults
{
    uint32_t     numPets;                   ///< Number of the detected pets
    QFDSPetInfo  petInfo[QFDSPetCountMax];  ///< Pets information
};

/// @brief Structure of face or pet results
struct QFDSResultSet
{
    QFDSFeatureSetType  setType;   ///< The feature set type
    int32_t             size;      ///< Size of this structure
    union
    {
        QFDSFaceResults faceResults;  ///< Results of human detection
        QFDSPetResults  petResults;   ///< Results of pet detction
    };
};

/// @brief Result container of face and pet results
struct QFDSResults
{
    int32_t         numSets;                        ///< Number of result sets
    QFDSResultSet   resultSets[QFDSFeatureSetMax];  ///< Sets of detection results
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief FD service interface.
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
class FDService
{
public:
    FDService() = default;
    virtual ~FDService() = default;

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    /// Query
    ///
    /// @brief  FD service query function to get the solutions and buffer requirements.
    ///
    /// @param  rQueryData  Reference to query data for the list of solution information.
    ///
    /// @return FDStatusSuccess if successful
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    virtual QFDSStatus Query(
        QFDSQueryData& rQueryData) = 0;

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    /// Initialize
    ///
    /// @brief  FD service initialization function.
    ///
    /// @param  rInitializeData   Reference to initialize data structure
    ///
    /// @return FDStatusSuccess if successful
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    virtual QFDSStatus Initialize(
        QFDSInitializeData& rInitializeData) = 0;

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    /// Process
    ///
    /// @brief  FD service request processing function.
    ///
    /// @param  rRequest   Reference to QFDS per-frame settings.
    /// @param  rFrameInfo Reference to image frame information.
    /// @param  rResults   Reference to FD results.
    ///
    /// @return FDStatusSuccess if successful
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    virtual QFDSStatus Process(
        QFDSRequest&   rRequest,
        QFDSFrameInfo& rFrameInfo,
        QFDSResults&   rResults) = 0;

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    /// Destroy
    ///
    /// @brief  FD service destroy function.
    ///
    /// @return FDStatusSuccess if successful
    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    virtual QFDSStatus Destroy() = 0;
private:
    FDService(const FDService&)            = delete;    ///< Disallow the copy constructor
    FDService& operator=(const FDService&) = delete;    ///< Disallow assignment operator
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Creates an FD service instance.
///
/// @return QFDSHandle
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
typedef QFDSHandle (*QFDSCREATE)();

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Destroy an FD service instance.
///
/// @param[in] hQFDService  Handle of the QFD Service instance.
///
/// @return FDStatusSuccess if successful
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
typedef QFDSStatus (*QFDSDESTORY)(QFDSHandle hQFDService);

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Query an FD service.
///
/// @param[in] rQueryData  Reference to query data for the list of solution information.
///
/// @return FDStatusSuccess if successful
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
typedef QFDSStatus (*QFDSQUERYINFO)(QFDSQueryData& rQueryData);

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Initialize an FD service.
///
/// @param[in] rInitializeData  Reference to initialize data structure
///
/// @return FDStatusSuccess if successful
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
typedef QFDSStatus (*QFDSINITIALIZE)(QFDSInitializeData& rInitializeData);

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Process a request.
///
/// @param[in]  rRequest    Reference to per-frame settings.
/// @param[in]  rFrameInfo  Reference to the frame information.
/// @param[out] rResults    Reference to FD results.
///
/// @return FDStatusSuccess if successful
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
typedef QFDSStatus (*QFDSPROCESS)(QFDSRequest& rRequest, QFDSFrameInfo& rFrameInfo, QFDSResults& rResults);

/// @brief QFD Service interface entry point.
struct QFDSInterface
{
    uint32_t        size;           ///< Size of this structure. Mismatch in size is a warning to the client that the
                                    ///  interface used by the client does not match the interface used by the library

    uint32_t        majorVersion;   ///< Major version of the interface. Mismatch in major version is a fatal error that
                                    ///  the interface used by the client is incompatible to the interface used by the library.

    uint32_t        minorVersion;   ///< Minor version of the interface. Mismatch in minor version but not in major
                                    ///  number is not an error condition.

    QFDSCREATE      pCreate;        ///< Function used to create an FD Service.

    QFDSDESTORY     pDestroy;       ///< Function used to destroy an FD Service

    QFDSQUERYINFO   pQuery;         ///< Function uesd to query solution information and buffer requiremnets

    QFDSINITIALIZE  pInitialize;    ///< Function used to initialize an FD Service.

    QFDSPROCESS     pProcess;       ///< Function used to process frame requests and get results.
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// @brief Entry point called by the client.
///
/// @param[out] rInterface  Reference to FD service versions and entry functions.
///
/// @return None
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
typedef void (*PFQFDSERVICEENTRY) (QFDSInterface& rInterface);

#ifdef __cplusplus
extern "C" {
#endif // __cplusplus

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/// FDServiceEntry
///
/// @brief  Get FD service entry point
///
/// @param  rInterface  Reference to FD service versions and entry functions.
///
/// @return None
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
QFDS_VISIBILITY_PUBLIC void FDServiceEntry(
    QFDSInterface& rInterface);

#ifdef __cplusplus
}
#endif // __cplusplus

#endif // #ifndef QFDSERVICEINTERFACE_H