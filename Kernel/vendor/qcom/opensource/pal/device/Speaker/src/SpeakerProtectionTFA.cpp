#define LOG_TAG "PAL: SpeakerProtectionTFA"
#define LOG_TAG2 "PAL: SpeakerFeedbackTFA"

#include "SpeakerProtectionTFA.h"
#include "PalAudioRoute.h"
#include "ResourceManager.h"
#include "SessionAlsaUtils.h"
#include "kvh2xml.h"
#include <agm/agm_api.h>

#include "SessionAR.h"

#include <fstream>
#include <sstream>

#ifdef SEC_AUDIO_COMMON
#include "SecPalDefs.h"
#endif

#ifdef ENABLE_TFA98XX_SUPPORT

std::mutex SpeakerProtectionTFA::cal_mutex;
std::condition_variable SpeakerProtectionTFA::cal_wait_cond;

#define PAL_SP_TFA_VERSION "Goodix_TFA9866_SB70_Q8_20251201_1"

#define DEFAULT_PERIOD_SIZE 256
#define DEFAULT_PERIOD_COUNT 4

#define TFA2_FW_X_DATA_UM_SCALE (262)
#define TFA2_FW_T_DATA_SCALE (16384)
#define SSRM_DEFAULT_SPK_TEMP (0x7FFFFFFF)
#define TFADSP_DEFAULT_CAL_TEMP (25)
#define TFADSP_MAGIC_CODE_DEBUG_ON (123451)
#define TFADSP_MAGIC_CODE_DEBUG_OFF (123450)
#define TFADSP_DEBUG_NUMBER_MIN (1000000000)
#ifdef TFADSP_LIVEDATA_LOGGING
#define TFADSP_LIVEDATA_LOGGING_START (123452)
#define TFADSP_LIVEDATA_LOGGING_STOP (123453)
#define TFADSP_LIVEDATA_SET_MEMTRACK_FILE "/data/vendor/audio/set_memtrack.bin"
#define TFADSP_LIVEDATA_MEMTRACK_LOGGING_FILE "/data/vendor/audio/memtrack_data.bin"
#endif
#define TFADSP_RX_STREAM_INFO_FILE "/data/vendor/audio/stream_tinymix.cfg"
#define SND_CARD_VIRTUAL 100

#define PARAM_ID_TFADSP_SET_COMMAND 0x1000B921
#define PARAM_ID_TFADSP_GET_RESULT  0x1000B922
#define PARAM_ID_TFADSP_SET_RE25C   0x1000B926
#define PARAM_ID_TFADSP_CALIBRATE   0x1000B924
#define PARAM_ID_TFADSP_DEBUG_CONTROL 0x1000B928
#define PARAM_ID_TFADSP_GET_STATE 0x1000B929
#define PARAM_ID_TFADSP_GET_PROCESS_STATE 0x1000B92A
#define PARAM_ID_TFADSP_SET_SSRM  0x1000B92B
#define PARAM_ID_TFADSP_GET_SSRM  0x1000B92C

#define GET_LIB_VERSION         0x000080FD    /* TFADSP library version */
#ifdef TFADSP_V70_NEW_BIGDATA
#define GET_DATA_LOGGER         0x000081BE  /* Get Blackbox data */
#define GET_DATA_LOGGER_VER     0x800001
#define GET_DATA_LOGGER_ITEMS   7
#else
#define GET_DATA_LOGGER         0x0000818D  /* Get Blackbox data */
#endif
#define GET_STATUS_CHANGE       0x0000808D  /* Get calibration result */
#define GET_RE25C_CMD           0x00008185
#define SET_RE25C_CMD           0x00008105
#define CUSTOM_PARAM_GET_TSPKR  0x000081A8  /* SB.GetTSpkr */
#define CUSTOM_PARAM_SET_TSURF  0x00008F01

#define PAL_ALIGN_8BYTE(x)    (((x) + 7) & (~7))

#define TFADSP_FLAG_CALIBRATION_DONE (1 << 0)
#define TFADSP_FLAG_DAMAGED_SPEAKER_P (1 << 1)
#define TFADSP_FLAG_DAMAGED_SPEAKER_S (1 << 2)
#define TFADSP_FLAG_DAMAGED_VSENSE_P (1 << 3)
#define TFADSP_FLAG_DAMAGED_VSENSE_S (1 << 4)
#define TFADSP_FLAG_DAMAGED_FRES_P (1 << 5)
#define TFADSP_FLAG_DAMAGED_FRES_S (1 << 6)

#define SSRM_INTERVAL_MS (10000)
#define SYSFS_NODE_POWER_STATE "/sys/class/tfa/tfa_stc/power_state"
#define SYSFS_NODE_POWER_STATE_R "/sys/class/tfa/tfa_stc/power_state_r"
#define SYSFS_NODE_OCP_NOCLK "/sys/class/tfa/tfa_stc/ocp_noclk"
#define SYSFS_NODE_REF_TEMP "/sys/class/tfa/tfa_cal/ref_temp"
#define SYSFS_NODE_CAL_CONFIG "/sys/class/tfa/tfa_cal/config"

#define CAL_STATUS_CHECK_INTERVAL_MS 100
#define CAL_STATUS_CHECK_TIMEOUT_COUNT 20 // 100ms * 20 = 2 sec

#define DUMMY_CAL_VALUE 6200 /* top spk. */
#define DUMMY_CAL_VALUE_R 6400 /* bottom spk. */
#define MAX_RE25C_VALUE 6553600 // 100 ohm : 100 * 65536

#define TFA_PRIMARY_DEVICE 0
#define TFA_SECONDARY_DEVICE 1
#define DUMMY_CAL_FILE "/sys/class/tfa/tfa_cal/dummy_cal"
#define DUMMY_CAL_FILE_R "/sys/class/tfa/tfa_cal/dummy_cal_r"

#define TFA_CAL_STATE_EFS_FILE "/efs/tfa_cal/status"
#define TFA_CAL_RDC_EFS_FILE "/efs/tfa_cal/rdc"
#define TFA_CAL_RDC_R_EFS_FILE "/efs/tfa_cal/rdc_r"
#define TFA_CAL_TEMP_EFS_FILE "/efs/tfa_cal/temp"
#define TFA_CAL_TEMP_R_EFS_FILE "/efs/tfa_cal/temp_r"

#define TFA_SPK_LEFT    0
#define TFA_SPK_RIGHT   1

#define TFA_CAL_FAIL    0
#define TFA_CAL_SUCCESS 1

#define TFA_CAL_IDLE        0 // not started or done
#define TFA_CAL_ON_GOING    1

#define TFADSP_STATE_IDLE      0 // not started
#define TFADSP_STATE_ACTIVE    1

#define TFADSP_ACTIVATION_POLLING_MAX_COUNT 250
#define TFADSP_ACTIVATION_POLLING_INTERVAL 2000 // 2000us(2ms)

#define TFA_ACTIVE_DEVICE_LEFT 1
#define TFA_ACTIVE_DEVICE_RIGHT 2

#define TFA_MAX_SPKT 512

#define TFA_NO_ERR 0
#define TFA_ERR_MIXER -100
#define TFA_ERR_TX_PCM -101


std::shared_ptr<Device> SpeakerFeedbackTFA::obj = nullptr;

struct pcm * SpeakerProtectionTFA::txPcm = NULL;
struct pal_device_info SpeakerProtectionTFA::vi_device;
struct pal_stream_attributes SpeakerProtectionTFA::sAttrRx;
struct mixer *SpeakerProtectionTFA::virtMixer;
struct mixer *SpeakerProtectionTFA::hwMixer;

struct agmMetaData {
    uint8_t *buf;
    uint32_t size;
    agmMetaData(uint8_t *b, uint32_t s)
        :buf(b),size(s) {}
};

int32_t SpeakerProtectionTFA::tfa_dsp_get_miid(const char *controlName, mixer_ctl **mixer_ctrl)
{
    int32_t ret = TFA_NO_ERR;
    std::shared_ptr<Device> dev = nullptr;
    struct pal_device device;
    Stream *stream = NULL;
    Session *session = NULL;
    std::vector<Stream*> activeStreams;
    struct mixer_ctl *ctrl = NULL;
    std::string backEndName;
    int pcmDevId;

    PAL_DBG(LOG_TAG, "Begin");

    memset(&device, 0, sizeof(device));
    device.id = PAL_DEVICE_OUT_SPEAKER;
    dev = Device::getInstance(&mDeviceAttr, rm);
    if (NULL == dev) {
        PAL_ERR(LOG_TAG, "dev is NULL");
        ret = -1;
        goto exit;
    }

    ret = rm->getActiveStream_l(activeStreams, dev);
    if ((TFA_NO_ERR != ret) || (activeStreams.size() == 0)) {
        PAL_ERR(LOG_TAG, "no active stream available");
        goto exit;
    }

    stream = static_cast<Stream *>(activeStreams[0]);
    if (NULL == stream) {
        PAL_ERR(LOG_TAG, "stream is NULL");
        ret = -1;
        goto exit;
    }

    stream->getAssociatedSession(&session);
    if (NULL == session) {
        PAL_ERR(LOG_TAG, "session is NULL");
        ret = -1;
        goto exit;
    }

    ret = rm->getBackendName(PAL_DEVICE_OUT_SPEAKER, backEndName);
    if (TFA_NO_ERR != ret) {
        PAL_ERR(LOG_TAG, "Failed to obtain the rx snd device name");
        goto exit;
    }

    PAL_DBG(LOG_TAG, "backEndName.c_str() = %s", backEndName.c_str());
    if (tfadsp_rx_miid == 0) {
        //ret = session->getMIID(backEndName.c_str(), MODULE_SP, &tfadsp_rx_miid);
        ret = dynamic_cast<SessionAR*>(session)->getMIID(backEndName.c_str(), MODULE_SP, &tfadsp_rx_miid);
        if (TFA_NO_ERR != ret) {
            PAL_ERR(LOG_TAG, "Failed to get tag info, ret = %d", ret);
            tfadsp_rx_miid = 0;
            goto exit;
        }
    }
    PAL_DBG(LOG_TAG, "tfadsp_rx_miid = 0x%x", tfadsp_rx_miid);

    //ctrl = session->getFEMixerCtl(controlName, &device, PAL_AUDIO_OUTPUT);
    ctrl = dynamic_cast<SessionAR*>(session)->getFEMixerCtl(controlName, &pcmDevId, PAL_AUDIO_OUTPUT);
    if (NULL == ctrl) {
        PAL_ERR(LOG_TAG, "Failed to get session mixer control");
        ret = -1;
        goto exit;
    }

exit:
    *mixer_ctrl = ctrl;
    PAL_DBG(LOG_TAG, "End - return %d", ret);
    return ret;
}


int32_t SpeakerProtectionTFA::tfa_dsp_msg_write(uint32_t param_id, const uint8_t *buffer, int len)
{
    const char *controlName = "setParam";
    apm_module_param_data_t *header = NULL;
    struct mixer_ctl *ctrl = NULL;
    int32_t status = TFA_NO_ERR;

    PAL_DBG(LOG_TAG, "msg len %d", len);
    status = tfa_dsp_get_miid(controlName, &ctrl);
    if (ctrl != NULL && buffer != NULL && len > 0 && status == TFA_NO_ERR) {
        char *payload;
        int pkg_size = PAL_ALIGN_8BYTE(len + sizeof(apm_module_param_data_t));
        PAL_DBG(LOG_TAG, "pkg_size = %d", pkg_size);

        payload = (char *)calloc(1, pkg_size);
        if (payload) {
            header = (apm_module_param_data_t *)payload;
            header->module_instance_id = tfadsp_rx_miid;
            header->param_id = param_id;
            header->param_size = len;
            header->error_code = 0;
            memcpy(payload + sizeof(apm_module_param_data_t), buffer, len);

            status = mixer_ctl_set_array(ctrl, payload, pkg_size);
            if (status != TFA_NO_ERR)
                PAL_ERR(LOG_TAG, "mixer_ctl_set_array error %d", status);
            usleep(5000);
            free(payload);
        } else {
            PAL_ERR(LOG_TAG,"calloc is failed");
        }
    }
    PAL_DBG(LOG_TAG, "End - status %d", status);
    return status;
}

int32_t SpeakerProtectionTFA::tfa_dsp_msg_read(uint8_t *buffer, int len)
{
    const char *controlName = "getParam";
    apm_module_param_data_t *header = NULL;
    struct mixer_ctl *ctrl = NULL;
    int32_t status = TFA_NO_ERR;

    PAL_DBG(LOG_TAG, "buffer len %d", len);
    status = tfa_dsp_get_miid(controlName, &ctrl);

    if (ctrl != NULL && buffer != NULL && len > 0 && status == TFA_NO_ERR) {
        char *payload;
        int pkg_size = PAL_ALIGN_8BYTE(len + sizeof(apm_module_param_data_t));

        payload = (char *)calloc(1, pkg_size);
        if (payload) {
            header = (apm_module_param_data_t *)payload;
            header->module_instance_id = tfadsp_rx_miid;
            header->param_id = PARAM_ID_TFADSP_GET_RESULT;
            header->param_size = len;
            header->error_code = 0;

            status = mixer_ctl_set_array(ctrl, payload, pkg_size);
            if (status != TFA_NO_ERR) {
                PAL_ERR(LOG_TAG, "mixer_ctl_set_array error %d", status);
            } else {
                status = mixer_ctl_get_array(ctrl, payload, pkg_size);
                if (status != TFA_NO_ERR)
                    PAL_ERR(LOG_TAG, "mixer_ctl_get_array error %d", status);
            }
            if (status == TFA_NO_ERR) {
                memcpy(buffer, payload + sizeof(apm_module_param_data_t), len);
                PAL_DBG(LOG_TAG, "read buffer : 0x%x, 0x%x, 0x%x, 0x%x", buffer[0], buffer[1], buffer[2], buffer[3]);
            }
            free(payload);
        } else {
            PAL_ERR(LOG_TAG,"calloc is failed");
        }
    }
    PAL_DBG(LOG_TAG, "End - status %d", status);
    return status;
}

int32_t SpeakerProtectionTFA::tfa_dsp_get_param(uint8_t *buffer, int buf_len, uint32_t param_id)
{
    const char *controlName = "getParam";
    apm_module_param_data_t *header = NULL;
    struct mixer_ctl *ctrl = NULL;
    int32_t status = TFA_NO_ERR;

    PAL_DBG(LOG_TAG, "buffer len %d", buf_len);
    status = tfa_dsp_get_miid(controlName, &ctrl);

    if (ctrl != NULL && buffer != NULL && buf_len > 0 && status == TFA_NO_ERR) {
        char *payload;
        int pkg_size = PAL_ALIGN_8BYTE(buf_len + sizeof(apm_module_param_data_t));

        payload = (char *)calloc(1, pkg_size);
        if (payload) {
            header = (apm_module_param_data_t *)payload;
            header->module_instance_id = tfadsp_rx_miid;
            header->param_id = param_id; // PARAM_ID_TFADSP_GET_STATE or PARAM_ID_TFADSP_GET_PROCESS_STATE
            header->param_size = buf_len;
            header->error_code = 0;

            status = mixer_ctl_set_array(ctrl, payload, pkg_size);
            if (status != TFA_NO_ERR) {
                PAL_ERR(LOG_TAG, "mixer_ctl_set_array error %d", status);
            } else {
                status = mixer_ctl_get_array(ctrl, payload, pkg_size);
                if (status != TFA_NO_ERR)
                    PAL_ERR(LOG_TAG, "mixer_ctl_get_array error %d", status);
            }
            if (status == TFA_NO_ERR) {
                memcpy(buffer, payload + sizeof(apm_module_param_data_t), buf_len);
                if (buf_len >= 4)
                    PAL_DBG(LOG_TAG, "read buffer : 0x%x, 0x%x, 0x%x, 0x%x", buffer[0], buffer[1], buffer[2], buffer[3]);
            }
            free(payload);
        } else {
            PAL_ERR(LOG_TAG,"calloc is failed");
        }
    }
    PAL_DBG(LOG_TAG, "End - status %d", status);
    return status;
}

int32_t SpeakerProtectionTFA::tfa_dsp_read_lib_version()
{
    int32_t ret = TFA_NO_ERR;
    uint8_t cmd_buf[TFADSP_LIB_VER_MAX_LEN*4] = {0, };
    uint32_t cmd = GET_LIB_VERSION;

    PAL_DBG(LOG_TAG, "Begin");

    memcpy(&cmd_buf[0], (uint8_t *)&cmd, 4);

    ret = tfa_dsp_msg_write(PARAM_ID_TFADSP_SET_COMMAND, (const uint8_t *)cmd_buf, 4);
    if (ret == TFA_NO_ERR) {
        ret = tfa_dsp_msg_read(cmd_buf, sizeof(cmd_buf));
        if (ret == TFA_NO_ERR) {
            memset(tfadsp_ver, 0, TFADSP_LIB_VER_MAX_LEN);
            for (int i=4, j=0; i < TFADSP_LIB_VER_MAX_LEN*4; i+=4, j++) {
                tfadsp_ver[j] = cmd_buf[i];
                if (cmd_buf[i] == 0)
                    break;
            }
        }
        PAL_DBG(LOG_TAG, "library version : %s", tfadsp_ver);
    } else {
        PAL_ERR(LOG_TAG,"tfa_dsp_msg_write failed %d", ret);
    }

    return ret;
}

SpeakerProtectionTFA::SpeakerProtectionTFA(struct pal_device *device,
                        std::shared_ptr<ResourceManager> Rm):Device(device, Rm)
{
    int status = TFA_NO_ERR;
    rm = Rm;
    struct pal_device_info devinfo = {};

    active_state = false;
    exit_ssrm_thread = false;
#ifdef TFADSP_ACTIVATION_THREAD
    activate_tfadsp_thread_running = false;
#endif
#ifdef TFADSP_LIVEDATA_LOGGING
    livedata_logging_thread_running = false;
#endif
    cal_suc_p = TFA_CAL_SUCCESS;
    cal_suc_s = TFA_CAL_SUCCESS;
    cal_val_p = get_dummy_cal(TFA_PRIMARY_DEVICE);
    cal_val_s = get_dummy_cal(TFA_SECONDARY_DEVICE);
    cal_status = TFA_CAL_IDLE;

    rcv_temp = SSRM_DEFAULT_SPK_TEMP;
    spk_temp = SSRM_DEFAULT_SPK_TEMP;
    amp_ssrm.temperature = SSRM_DEFAULT_SPK_TEMP;

    active_spk_dev_count = 0;
    bigdata_read = false;
    tfadsp_state = TFADSP_STATE_IDLE;
    debug_mode = false;
    skip_activate_tfadsp = false;
    memset(tfadsp_ver, 0, TFADSP_LIB_VER_MAX_LEN);

    PAL_DBG(LOG_TAG, "SpeakerProtectionTFA Constructor");

    memset(&mDeviceAttr, 0, sizeof(struct pal_device));
    memcpy(&mDeviceAttr, device, sizeof(struct pal_device));
    PAL_DBG(LOG_TAG, "Device Id %d", device->id);

    rm->getDeviceInfo(PAL_DEVICE_OUT_SPEAKER, PAL_STREAM_PROXY, "", &devinfo);
    PAL_DBG(LOG_TAG, "Number of Channels %d", devinfo.channels);

    rm->getDeviceInfo(PAL_DEVICE_IN_VI_FEEDBACK, PAL_STREAM_PROXY, "", &vi_device);
    PAL_DBG(LOG_TAG, "Number of Channels for VI path is %d", vi_device.channels);
    // Getting mixture controls from Resource Manager
    status = rm->getVirtualAudioMixer(&virtMixer);
    if (status) {
        PAL_ERR(LOG_TAG,"virt mixer error %d", status);
    }
    status = rm->getHwAudioMixer(&hwMixer);
    if (status) {
        PAL_ERR(LOG_TAG,"hw mixer error %d", status);
    }

    load_cal_file();
    cal_temp = get_cal_temp();

    surft_left = SSRM_DEFAULT_SPK_TEMP;
    surft_right = SSRM_DEFAULT_SPK_TEMP;
    tfadsp_rx_miid = 0;

    memset((void *)tfa_bigdata.value, 0,
            NUM_OF_SPEAKER * NUM_OF_BIGDATA_ITEM * sizeof(tfa_bigdata.value[MAX_TEMP_L]));
    memset((void *)tfa_bigdata_param.value, 0,
            NUM_OF_SPEAKER * NUM_OF_BIGDATA_ITEM * sizeof(tfa_bigdata_param.value[MAX_TEMP_L]));

#if defined(SEC_AUDIO_DUAL_SPEAKER) || defined(SEC_AUDIO_SCREEN_MIRRORING) // { SUPPORT_VOIP_VIA_SMART_VIEW
    curMuteStatus = PAL_DEVICE_SPEAKER_UNMUTE;
#endif // } SUPPORT_VOIP_VIA_SMART_VIEW
}

SpeakerProtectionTFA::~SpeakerProtectionTFA()
{
    PAL_DBG(LOG_TAG, "SpeakerProtectionTFA Destructor");
}

int32_t SpeakerProtectionTFA::setParameter(uint32_t param_id, void *param)
{
    int32_t ret = TFA_NO_ERR;

    PAL_DBG(LOG_TAG, "Set parameters param_id %d", param_id);

#if defined(SEC_AUDIO_DUAL_SPEAKER) || defined(SEC_AUDIO_SCREEN_MIRRORING) // { SUPPORT_VOIP_VIA_SMART_VIEW
    struct audio_route *audioRoute = NULL;
    if (ret != TFA_NO_ERR) {
        PAL_ERR(LOG_TAG, "Failed to get the resourcemanager %d", ret);
        return ret;
    }
    ret = rm->getAudioRoute(&audioRoute);
    if (ret != TFA_NO_ERR) {
        PAL_ERR(LOG_TAG, "Failed to get the audio_route address status %d", ret);
        return ret;
    }

    if (param_id == PAL_PARAM_ID_SPEAKER_STATUS) {
        pal_param_speaker_status_t* param_speaker_status = (pal_param_speaker_status_t *)param;
        if (curMuteStatus == PAL_DEVICE_SPEAKER_MUTE) { // current : full mute
            if (param_speaker_status->mute_status == PAL_DEVICE_SPEAKER_UNMUTE) {
                disableDevice(audioRoute, "amp-mute");
                curMuteStatus = PAL_DEVICE_SPEAKER_UNMUTE; // full mute -> full unmute
            }
        } else { // current : full unmute, upper mute, upper unmute
            if (param_speaker_status->mute_status == PAL_DEVICE_SPEAKER_MUTE) {
                if (curMuteStatus == PAL_DEVICE_UPPER_SPEAKER_MUTE) {
                    disableDevice(audioRoute, "upper-spk-amp-mute");
                }
                enableDevice(audioRoute, "amp-mute");
                curMuteStatus = PAL_DEVICE_SPEAKER_MUTE; // upper mute or full unmute -> full mute
            } else if (param_speaker_status->mute_status == PAL_DEVICE_UPPER_SPEAKER_MUTE) {
                enableDevice(audioRoute, "upper-spk-amp-mute");
                curMuteStatus = PAL_DEVICE_UPPER_SPEAKER_MUTE; // full unmute -> upper mute
            } else if (param_speaker_status->mute_status == PAL_DEVICE_UPPER_SPEAKER_UNMUTE) {
                disableDevice(audioRoute, "upper-spk-amp-mute");
                curMuteStatus = PAL_DEVICE_SPEAKER_UNMUTE; // upper mute -> full unmute
            }
        }
    }
#endif // } SUPPORT_VOIP_VIA_SMART_VIEW

    switch (param_id) {
        case PAL_PARAM_ID_SEPAKER_AMP_RUN_CAL: // 3000
            PAL_DBG(LOG_TAG, "PAL_PARAM_ID_SEPAKER_AMP_RUN_CAL");
            if (param) {
                pal_param_cal_trigger_t* param_cal_trigger = (pal_param_cal_trigger_t *)param;
                PAL_DBG(LOG_TAG, "param_cal_trigger enable %d", param_cal_trigger->enable);
            }
            ret = run_calibration();
            break;
        case PAL_PARAM_ID_SPEAKER_AMP_TEMPERATURE_RCV:
            PAL_DBG(LOG_TAG, "PAL_PARAM_ID_SPEAKER_AMP_TEMPERATURE_RCV");
            if (param) {
                pal_param_amp_ssrm_t* param_amp_temp = (pal_param_amp_ssrm_t *)param;
                surft_left = param_amp_temp->temperature;
                PAL_DBG(LOG_TAG, "param_amp_temp(left) temperature %d", surft_left);
                if (surft_left == TFADSP_MAGIC_CODE_DEBUG_ON) {
                    PAL_ERR(LOG_TAG, "Debug_Mode_ON");
                    debug_mode = true;
                } else if (surft_left == TFADSP_MAGIC_CODE_DEBUG_OFF) {
                    PAL_ERR(LOG_TAG, "Debug_Mode_OFF");
                    debug_mode = false;
                #ifdef TFADSP_LIVEDATA_LOGGING
                    livedata_logging_thread_running = false;
                #endif
                } else {
                    if (debug_mode == true) {
                        if (surft_left >= TFADSP_DEBUG_NUMBER_MIN && surft_left < SSRM_DEFAULT_SPK_TEMP) {
                            PAL_ERR(LOG_TAG, "DEBUG MODE, Handle a debug command");
                            handle_debug_command(surft_left);
                        }
                    #ifdef TFADSP_LIVEDATA_LOGGING
                        else if (surft_left == TFADSP_LIVEDATA_LOGGING_START) {
                            PAL_DBG(LOG_TAG, "TFADSP_LIVEDATA_LOGGING_START - thread_running %d, tfadsp_state %d",
                                livedata_logging_thread_running, tfadsp_state);
                            if (livedata_logging_thread_running == false && tfadsp_state >= TFADSP_STATE_ACTIVE) {
                                std::thread LivedataLoggingThread(&SpeakerProtectionTFA::Livedata_Logging_Thread, this);
                                LivedataLoggingThread.detach();
                            }
                        } else if (surft_left == TFADSP_LIVEDATA_LOGGING_STOP) {
                            PAL_DBG(LOG_TAG, "TFADSP_LIVEDATA_LOGGING_STOP");
                            livedata_logging_thread_running = false;
                        }
                    #endif // TFADSP_LIVEDATA_LOGGING
                    } else {
                        set_sknt_control();
                    }
                }
            }
            break;
        case PAL_PARAM_ID_SPEAKER_AMP_TEMPERATURE_SPK:
            PAL_DBG(LOG_TAG, "PAL_PARAM_ID_SPEAKER_AMP_TEMPERATURE_SPK");
            if (param) {
                pal_param_amp_ssrm_t* param_amp_temp = (pal_param_amp_ssrm_t *)param;
                surft_right = param_amp_temp->temperature;
                PAL_DBG(LOG_TAG, "param_amp_temp(right) temperature %d", surft_right);
                if (debug_mode == false) {
                    set_sknt_control();
                }
            }
            break;
        default:
            PAL_DBG(LOG_TAG, "Unknown param_id %d", param_id);
    }

    return ret;
}

int32_t SpeakerProtectionTFA::getParameter(uint32_t param_id, void **param)
{
    (void ) param;
    PAL_DBG(LOG_TAG, "Get parameters param_id=0x%x", param_id);

    switch (param_id) {
        case PAL_PARAM_ID_SPEAKER_AMP_TEMPERATURE_RCV:
            PAL_DBG(LOG_TAG, "PAL_PARAM_ID_SPEAKER_AMP_TEMPERATURE_RCV");
            if (debug_mode == true) {
                if (tfadsp_state >= TFADSP_STATE_ACTIVE) {
                    uint8_t cmd_buf[12] = {0, };
                    int32_t state = 0;
                    int32_t ret = tfa_dsp_get_param(cmd_buf, 4, PARAM_ID_TFADSP_GET_STATE);
                    if (ret == TFA_NO_ERR) {
                        state = *((int32_t *)cmd_buf);
                        amp_ssrm.temperature = state;
                        *param = (void *)&amp_ssrm;
                        PAL_ERR(LOG_TAG, "DEBUG MODE, tfadsp state %d", state);
                    }
                }
            } else {
                get_spkt_data();
                amp_ssrm.temperature = rcv_temp;
                *param = (void *)&amp_ssrm;
                PAL_DBG(LOG_TAG, "TEMPERATURE_RCV return %d", amp_ssrm.temperature);
            }
            break;
        case PAL_PARAM_ID_SPEAKER_AMP_TEMPERATURE_SPK:
            PAL_DBG(LOG_TAG, "PAL_PARAM_ID_SPEAKER_AMP_TEMPERATURE_SPK");
            if (debug_mode == true) {
                if (tfadsp_state >= TFADSP_STATE_ACTIVE) {
                    uint8_t cmd_buf[12] = {0, };
                    int32_t state = 0;
                    int32_t ret = tfa_dsp_get_param(cmd_buf, 4, PARAM_ID_TFADSP_GET_PROCESS_STATE);
                    if (ret == TFA_NO_ERR) {
                        state = *((int32_t *)cmd_buf);
                        amp_ssrm.temperature = state;
                        *param = (void *)&amp_ssrm;
                        PAL_ERR(LOG_TAG, "DEBUG MODE, tfadsp_process state %d", state);
                    }
                }
            } else {
                get_spkt_data();
                amp_ssrm.temperature = spk_temp;
                *param = (void *)&amp_ssrm;
                PAL_DBG(LOG_TAG, "TEMPERATURE_SPK return %d", amp_ssrm.temperature);
            }
            break;
        case PAL_PARAM_ID_SPEAKER_AMP_BIGDATA_SAVE_RESET:
        case PAL_PARAM_ID_SPEAKER_AMP_BIGDATA_SAVE:
            PAL_DBG(LOG_TAG, "PAL_PARAM_ID_SPEAKER_AMP_BIGDATA_SAVE");
            tfa_bigdata_param = tfa_bigdata;
            *param = (void *)&tfa_bigdata_param;
            print_bigdata();
            if (param_id == PAL_PARAM_ID_SPEAKER_AMP_BIGDATA_SAVE_RESET) {
                reset_blackbox_data();
            }
            break;
        default:
            PAL_DBG(LOG_TAG, "Unknown param_id 0x%x", param_id);
    }

    return 0;
}

#ifdef SEC_AUDIO_ADD_FOR_DEBUG
void SpeakerProtectionTFA::dump(int fd)
{
    dprintf(fd, " \n");
    dprintf(fd, "Speaker Temperature info : \n");
    dprintf(fd, "\tmax_temperature L:%d(%d) R:%d(%d) \n",
            tfa_bigdata.value[MAX_TEMP_L], tfa_bigdata.value[KEEP_MAX_TEMP_L],
            tfa_bigdata.value[MAX_TEMP_R], tfa_bigdata.value[KEEP_MAX_TEMP_R]);
    dprintf(fd, "\ttemperature_over_cnt L:%d R:%d \n",
            tfa_bigdata.value[TEMP_OVER_L], tfa_bigdata.value[TEMP_OVER_R]);
    dprintf(fd, "\tmax_excursion L:%d R:%d \n",
            tfa_bigdata.value[MAX_EXCU_L], tfa_bigdata.value[MAX_EXCU_R]);
    dprintf(fd, "\texcursion_over_cnt L:%d R:%d \n",
            tfa_bigdata.value[EXCU_OVER_L], tfa_bigdata.value[EXCU_OVER_L]);
    dprintf(fd, "\tAMP DSP firmware version : %s \n", tfadsp_ver);
}
#endif

// dev=0 : Left, dev=1 : Right
int32_t SpeakerProtectionTFA::read_tfa_power_state(uint32_t dev)
{
    int32_t ret = -EINVAL;
    FILE *fd = NULL;
    char read_buf[10] = {0, };

    PAL_DBG(LOG_TAG, "dev %d", dev);
    if (dev == TFA_SPK_LEFT)
        fd = fopen(SYSFS_NODE_POWER_STATE, "r");
    else
        fd = fopen(SYSFS_NODE_POWER_STATE_R, "r");

    if (fd) {
        if (fread(read_buf, 1, 9, fd) > 0) {
            PAL_DBG(LOG_TAG, "read %s", read_buf);
            ret = atoi(read_buf);
        } else {
            PAL_ERR(LOG_TAG, "fread error");
        }
    } else {
        PAL_ERR(LOG_TAG, "fopen error");
    }

    if (fd)
        fclose(fd);
    return ret;
}

int SpeakerProtectionTFA::start()
{

    PAL_DBG(LOG_TAG, "Device start [%s]", PAL_SP_TFA_VERSION);

    if (active_spk_dev_count == 0) {
        int32_t ret = TFA_NO_ERR;
        
        ret = spkrProtProcessingMode(true);
        cal_status = TFA_CAL_IDLE;
        tfadsp_state = TFADSP_STATE_IDLE;
        active_state = true;
        if (ret == TFA_NO_ERR) {
#ifdef TFADSP_ACTIVATION_THREAD
            if (activate_tfadsp_thread_running == false) {
                std::thread TfadspActivateThread(&SpeakerProtectionTFA::Activate_Tfadsp_Thread, this);
                TfadspActivateThread.detach();
            } else {
                PAL_ERR(LOG_TAG, "activate_tfadsp_thread is running");
            }
#else
            activate_tfadsp();
#endif
        } else {
            PAL_DBG(LOG_TAG, "skip activate_tfadsp as Tx_VI is not active ");
        }
        bigdata_read = false;
    }
    PAL_DBG(LOG_TAG, "active_spk_dev_count %d --> %d", active_spk_dev_count, active_spk_dev_count+1);
    active_spk_dev_count++;

    Device::start();

    return TFA_NO_ERR;
}

int SpeakerProtectionTFA::stop()
{
    PAL_DBG(LOG_TAG, "Device stop, active_spk_dev_count %d --> %d", active_spk_dev_count, active_spk_dev_count-1);

    active_spk_dev_count--;
    if (active_spk_dev_count == 0) {
        if (bigdata_read == false) {
            bigdata_read = true;
#ifdef TFADSP_V70_NEW_BIGDATA
            store_blackbox_data2();
#else
            store_blackbox_data();
#endif
        }
        activate_tfadsp_thread_running = false;
        active_state = false;
        tfadsp_state = TFADSP_STATE_IDLE;
#ifdef TFADSP_LIVEDATA_LOGGING
        livedata_logging_thread_running = false;
#endif
        spkrProtProcessingMode(false);
    }
    Device::stop();

    return 0;
}

/*
 *Opening audio session: Activate TFADSP
 *Assume TFADSP is already running ? ready to get message.
 *Use dummy calibration data if it fails (hard-coded).
 *Activate TFADSP to configure the algorithm for audio processing.
*/
void SpeakerProtectionTFA::activate_tfadsp()
{
    // read cal value from the cal file and send it to TFADSP
    int32_t ret = TFA_NO_ERR;
    uint8_t cmd_buf[12] = {0, };
    uint32_t cmd = SET_RE25C_CMD;
    uint32_t cal_p = 0;
    uint32_t cal_s = 0;
    uint32_t state = TFADSP_STATE_IDLE;

    PAL_DBG(LOG_TAG, "Begin");

    if (skip_activate_tfadsp == true) {
        // force to bypass tfadsp processing
        PAL_ERR(LOG_TAG, "skip activate_tfadsp --> do not send SetRe25c to tfadsp");
        return;
    }

#ifdef TFADSP_ACTIVATION_THREAD
    for (int i = 0; i < TFADSP_ACTIVATION_POLLING_MAX_COUNT; i++) {
        if (activate_tfadsp_thread_running == false)
            break;
        PAL_DBG(LOG_TAG, "tfa_dsp_get_param read_state polling %d", i+1);
        memset(&cmd_buf[0], 0, 12); // reset buffer
        ret = tfa_dsp_get_param(cmd_buf, 4, PARAM_ID_TFADSP_GET_STATE);
        state = *((uint32_t *)cmd_buf);
        if (ret == TFA_NO_ERR && state != TFADSP_STATE_IDLE) {
            PAL_DBG(LOG_TAG, "read_state success, tfadsp_state %d", state);
            break;
        }
        if (activate_tfadsp_thread_running == false)
            break;
        usleep(TFADSP_ACTIVATION_POLLING_INTERVAL);
    }
#else
    ret = tfa_dsp_get_param(cmd_buf, 4, PARAM_ID_TFADSP_GET_STATE);
    state = *((uint32_t *)cmd_buf);
#endif

    tfadsp_state = state;
    PAL_DBG(LOG_TAG, "tfadsp_state %d", tfadsp_state);

    if (ret != TFA_NO_ERR || state == TFADSP_STATE_IDLE) {
        PAL_ERR(LOG_TAG,"tfadsp is not in the active state");
        return;
    }

    get_rdc(&cal_val_p, &cal_val_s);
    if (cal_val_p == 0)
        cal_p = (DUMMY_CAL_VALUE*65536)/1000;
    else
        cal_p = (cal_val_p*65536)/1000;
    if (cal_val_s == 0)
        cal_s = (DUMMY_CAL_VALUE_R*65536)/1000;
    else
        cal_s = (cal_val_s*65536)/1000;

    PAL_DBG(LOG_TAG, "cal_val_p %d, 0x%x, cal_val_s %d, 0x%x", cal_val_p, cal_p, cal_val_s, cal_s);

    memcpy(&cmd_buf[0], (uint8_t *)&cmd, 4);
    if (active_device == TFA_ACTIVE_DEVICE_LEFT) {
        memcpy(&cmd_buf[4], (uint8_t *)&cal_p, 4);
        memcpy(&cmd_buf[8], (uint8_t *)&cal_p, 4);
    } else if (active_device == TFA_ACTIVE_DEVICE_RIGHT) {
        memcpy(&cmd_buf[4], (uint8_t *)&cal_s, 4);
        memcpy(&cmd_buf[8], (uint8_t *)&cal_s, 4);
    } else {
        memcpy(&cmd_buf[4], (uint8_t *)&cal_p, 4);
        memcpy(&cmd_buf[8], (uint8_t *)&cal_s, 4);
    }

    ret = tfa_dsp_msg_write(PARAM_ID_TFADSP_SET_RE25C, (const uint8_t *)cmd_buf, sizeof(cmd_buf));

    if (tfadsp_ver[0] == 0) {
        ret = tfa_dsp_read_lib_version();
    }

    if (debug_mode == true) {
        std::shared_ptr<Device> dev = nullptr;
        std::vector<Stream*> activestreams;
        std::vector<int> pcmDevIdRx;
        struct pal_device device;

        PAL_DBG(LOG_TAG, "Rx. Stream Information");
        memset(&device, 0, sizeof(device));
        device.id = PAL_DEVICE_OUT_SPEAKER;
        dev = Device::getInstance(&mDeviceAttr, rm);
        ret = rm->getActiveStream_l(activestreams, dev);
        if ((ret == TFA_NO_ERR) && (activestreams.size() != 0)) {
            char *pcmDeviceName = NULL;
            Stream *stream = static_cast<Stream *>(activestreams[0]);

            memset(&sAttrRx, 0, sizeof(sAttrRx));
            stream->getStreamAttributes(&sAttrRx);
            PAL_DBG(LOG_TAG, "Stream type %d, Direction %d", sAttrRx.type, sAttrRx.direction);
            stream_type = sAttrRx.type;
            pcmDevIdRx = rm->allocateFrontEndIds(sAttrRx, RX_HOSTLESS);
            if (pcmDevIdRx.size() > 0) {
                PAL_DBG(LOG_TAG, "PCM dev id: %d", pcmDevIdRx.at(0));
                pcmDeviceName = rm->getDeviceNameFromID(pcmDevIdRx.at(0));
                if (pcmDeviceName) {
                    FILE *fp;
                    PAL_DBG(LOG_TAG, "PCM dev name: %s", pcmDeviceName);
                    fp = fopen(TFADSP_RX_STREAM_INFO_FILE, "w");
                    if (fp) {
                        fprintf(fp, "%s,%d,0x%x", pcmDeviceName, SND_CARD_VIRTUAL, tfadsp_rx_miid);
                        fclose(fp);
                    }
                }
                rm->freeFrontEndIds(pcmDevIdRx, sAttrRx, RX_HOSTLESS);
                pcmDevIdRx.clear();
            }
        }
    }
}

/*
 *Closing audio session: Store blackbox
 *Send a message (GetDataLogger; 4 bytes) with: 0x0000818D
 *Read buffer (32 bytes) to get: channel (2) * 4 * data (4-byte) (for blackbox)
 *The read blackbox data is stored in global variable buffer.
*/
void SpeakerProtectionTFA::store_blackbox_data()
{
    int32_t ret = TFA_NO_ERR;
    uint8_t cmd_buf[32] = {0, };
    uint8_t zero_buf[32] = {0, };
    uint32_t *res_buf;
    uint32_t cmd = GET_DATA_LOGGER;
    int tmp = 0;

    PAL_DBG(LOG_TAG, "Begin");

    memcpy(&cmd_buf[0], (uint8_t *)&cmd, 4);

    ret = tfa_dsp_msg_write(PARAM_ID_TFADSP_SET_COMMAND, (const uint8_t *)cmd_buf, 4);
    if (ret == TFA_NO_ERR) {
        memset(&cmd_buf[0], 0, 4);
        ret = tfa_dsp_msg_read(cmd_buf, sizeof(cmd_buf));
    }

/*
 - structure of bigdata in SS
    int value[NUM_OF_SPEAKER*NUM_OF_BIGDATA_ITEM] = {
        max_temperature_L, max_temperature_R,
        temperature_over_cnt_L, temperature_over_cnt_R,
        max_excursion_L, max_excursion_R,
        excursion_over_cnt_L, excursion_over_cnt_R,
        keep_max_temperature_L, keep_max_temperature_R,
    };
 - structure of bigdata in Goodix
    int res_buf[NUM_OF_SPEAKER*(NUM_OF_BIGDATA_ITEM - 1)] = {
        max_excursion_L, max_temperature_L,
        excursion_over_cnt_L, temperature_over_cnt_L,
        max_excursion_R, max_temperature_R,
        excursion_over_cnt_R, temperature_over_cnt_R,
    };
*/
    if (ret == TFA_NO_ERR && (memcmp(cmd_buf, zero_buf, sizeof(zero_buf)) != 0)) {
        res_buf = (uint32_t *)cmd_buf;
        PAL_DBG(LOG_TAG, "Bigdata raw data1 0x%x, 0x%x 0x%x 0x%x", res_buf[0], res_buf[1], res_buf[2], res_buf[3]);
        PAL_DBG(LOG_TAG, "Bigdata raw data2 0x%x, 0x%x 0x%x 0x%x", res_buf[4], res_buf[5], res_buf[6], res_buf[7]);

        //max_temperature
        tmp = (int)(res_buf[1]/TFA2_FW_T_DATA_SCALE);
        if (tmp > tfa_bigdata.value[MAX_TEMP_L])
            tfa_bigdata.value[MAX_TEMP_L] = tmp;
        tmp = (int)(res_buf[5]/TFA2_FW_T_DATA_SCALE);
        if (tmp > tfa_bigdata.value[MAX_TEMP_R])
            tfa_bigdata.value[MAX_TEMP_R] = tmp;

        //temperature_over_cnt
        tfa_bigdata.value[TEMP_OVER_L] += (int)res_buf[3];
        tfa_bigdata.value[TEMP_OVER_R] += (int)res_buf[7];

        //max_excursion
        tmp = (int)(res_buf[0]/TFA2_FW_X_DATA_UM_SCALE);
        if (tmp > tfa_bigdata.value[MAX_EXCU_L])
            tfa_bigdata.value[MAX_EXCU_L] = tmp;
        tmp = (int)(res_buf[4]/TFA2_FW_X_DATA_UM_SCALE);
        if (tmp > tfa_bigdata.value[MAX_EXCU_R])
            tfa_bigdata.value[MAX_EXCU_R] = tmp;

        //excursion_over_cnt
        tfa_bigdata.value[EXCU_OVER_L] += (int)res_buf[2];
        tfa_bigdata.value[EXCU_OVER_R] += (int)res_buf[6];

        //keep_max_temperature
        if (tfa_bigdata.value[MAX_TEMP_L] > tfa_bigdata.value[KEEP_MAX_TEMP_L])
            tfa_bigdata.value[KEEP_MAX_TEMP_L] = tfa_bigdata.value[MAX_TEMP_L];

        if (tfa_bigdata.value[MAX_TEMP_R] > tfa_bigdata.value[KEEP_MAX_TEMP_R])
            tfa_bigdata.value[KEEP_MAX_TEMP_R] = tfa_bigdata.value[MAX_TEMP_R];

        print_bigdata();
    } else {
        PAL_ERR(LOG_TAG,"Bigdata read failed %d", ret);
    }
}

#ifdef TFADSP_V70_NEW_BIGDATA
/*
 *Closing audio session: Store blackbox
 *Send a message (GetDataLogger; 4 bytes) with: 0x000081BE
 *Read buffer (60 bytes) to get: 4 bytes + channel (2) * 7 * data (4-byte) (for blackbox)
 *The read blackbox data is stored in global variable buffer.
*/
void SpeakerProtectionTFA::store_blackbox_data2()
{
    int32_t ret = TFA_NO_ERR;
    uint8_t cmd_buf[60] = {0, };
    uint32_t *res_buf;
    uint32_t cmd = GET_DATA_LOGGER;
    int tmp = 0;

    PAL_DBG(LOG_TAG, "Begin");

    memcpy(&cmd_buf[0], (uint8_t *)&cmd, 4);

    ret = tfa_dsp_msg_write(PARAM_ID_TFADSP_SET_COMMAND, (const uint8_t *)cmd_buf, 4);
    if (ret == TFA_NO_ERR) {
        memset(&cmd_buf[0], 0, 4);
        ret = tfa_dsp_msg_read(cmd_buf, sizeof(cmd_buf));
    }

/*
 - structure of bigdata in SS
    int value[NUM_OF_SPEAKER*NUM_OF_BIGDATA_ITEM] = {
        max_temperature_L, max_temperature_R,
        temperature_over_cnt_L, temperature_over_cnt_R,
        max_excursion_L, max_excursion_R,
        excursion_over_cnt_L, excursion_over_cnt_R,
        keep_max_temperature_L, keep_max_temperature_R,
    };
 - structure of bigdata in Goodix
    int res_buf[15] = {
        commandVersion,
        cntMuteIn_L, cntMuteOut_L, openCircuit_L,
        temperature_over_cnt_L, excursion_over_cnt_L,
        max_temperature_L, max_excursion_L,
        cntMuteIn_R, cntMuteOut_R, openCircuit_R,
        temperature_over_cnt_R, excursion_over_cnt_R,
        max_temperature_R, max_excursion_R,
    };
*/
    res_buf = (uint32_t *)cmd_buf;
    PAL_DBG(LOG_TAG, "Bigdata - commandVersion: 0x%x", res_buf[0]);
    if (ret == TFA_NO_ERR && (res_buf[0]&0xffffff) == GET_DATA_LOGGER_VER) {
        uint8_t item_idx = 0;
        FILE *fd = NULL;
        char read_buf[32] = {0, };
        fd = fopen(SYSFS_NODE_OCP_NOCLK, "r");
        if (fd) {
            if (fread(read_buf, 1, sizeof(read_buf)-1, fd) > 0) {
                PAL_DBG(LOG_TAG, "Bigdata - ocp0,no_clk0,ocp1,no_clk1: %s", read_buf);
            } else {
                PAL_ERR(LOG_TAG,"%s fread error", SYSFS_NODE_OCP_NOCLK);
            }
            fclose(fd);
        } else {
            PAL_ERR(LOG_TAG,"%s fopen error", SYSFS_NODE_OCP_NOCLK);
        }

        //max_temperature
        tmp = (int)(res_buf[6]/TFA2_FW_T_DATA_SCALE);
        if (tmp > TFA_MAX_SPKT) {
            PAL_ERR(LOG_TAG,"corrupted speaker_l temperature %d", tmp);
            return;
        }
        if (tmp > tfa_bigdata.value[MAX_TEMP_L])
            tfa_bigdata.value[MAX_TEMP_L] = tmp;
        tmp = (int)(res_buf[13]/TFA2_FW_T_DATA_SCALE);
        if (tmp > TFA_MAX_SPKT) {
            PAL_ERR(LOG_TAG,"corrupted speaker_r temperature %d", tmp);
            return;
        }
        if (tmp > tfa_bigdata.value[MAX_TEMP_R])
            tfa_bigdata.value[MAX_TEMP_R] = tmp;

        for (int i=0; i < NUM_OF_SPEAKER; i++) {
            item_idx = i*GET_DATA_LOGGER_ITEMS;
            PAL_DBG(LOG_TAG, "Bigdata %d - cntMuteIn: %d, cntMuteOut: %d", i, res_buf[item_idx+1], res_buf[item_idx+2]);
            PAL_DBG(LOG_TAG, "Bigdata %d - openCircuit: %d", i, res_buf[item_idx+3]);
            PAL_DBG(LOG_TAG, "Bigdata %d - overTcnt: %d, overXcnt: %d", i, res_buf[item_idx+4], res_buf[item_idx+5]);
            PAL_DBG(LOG_TAG, "Bigdata %d - raw maxT: %d, raw maxX: %d", i, res_buf[item_idx+6], res_buf[item_idx+7]);
        }

        //temperature_over_cnt
        tfa_bigdata.value[TEMP_OVER_L] += (int)res_buf[4];
        tfa_bigdata.value[TEMP_OVER_R] += (int)res_buf[11];

        //max_excursion
        tmp = (int)(res_buf[7]/TFA2_FW_X_DATA_UM_SCALE);
        if (tmp > tfa_bigdata.value[MAX_EXCU_L])
            tfa_bigdata.value[MAX_EXCU_L] = tmp;
        tmp = (int)(res_buf[14]/TFA2_FW_X_DATA_UM_SCALE);
        if (tmp > tfa_bigdata.value[MAX_EXCU_R])
            tfa_bigdata.value[MAX_EXCU_R] = tmp;

        //excursion_over_cnt
        tfa_bigdata.value[EXCU_OVER_L] += (int)res_buf[5];
        tfa_bigdata.value[EXCU_OVER_R] += (int)res_buf[12];

        //keep_max_temperature
        if (tfa_bigdata.value[MAX_TEMP_L] > tfa_bigdata.value[KEEP_MAX_TEMP_L])
            tfa_bigdata.value[KEEP_MAX_TEMP_L] = tfa_bigdata.value[MAX_TEMP_L];

        if (tfa_bigdata.value[MAX_TEMP_R] > tfa_bigdata.value[KEEP_MAX_TEMP_R])
            tfa_bigdata.value[KEEP_MAX_TEMP_R] = tfa_bigdata.value[MAX_TEMP_R];

        print_bigdata();
    } else {
        PAL_ERR(LOG_TAG,"Bigdata read failed %d", ret);
    }
}
#endif // TFADSP_V70_NEW_BIGDATA

void SpeakerProtectionTFA::print_bigdata()
{
    PAL_DBG(LOG_TAG, "max_temperature_L %d, max_temperature_R %d, temperature_over_cnt_L %d, temperature_over_cnt_R %d",
        tfa_bigdata.value[MAX_TEMP_L] , tfa_bigdata.value[MAX_TEMP_R],
        tfa_bigdata.value[TEMP_OVER_L], tfa_bigdata.value[TEMP_OVER_R]);
    PAL_DBG(LOG_TAG, "max_excursion_L %d, max_excursion_R %d, excursion_over_cnt_L %d, excursion_over_cnt_R %d",
        tfa_bigdata.value[MAX_EXCU_L] , tfa_bigdata.value[MAX_EXCU_R],
        tfa_bigdata.value[EXCU_OVER_L], tfa_bigdata.value[EXCU_OVER_R]);
}

/*
 *Closing session: Write default TSpkr (related to Surface temperature control)
 *Set DEFAULT_REF_TEMP (25 degC, hard-coded) at powering down.
 *Write TSpkr data (SPK_TEMP_PRIM, SPK_TEMP_SCND) to TSpkrData file.
 *Return success / failure in resetting speaker temperature with the default value.
*/
int32_t SpeakerProtectionTFA::set_default_spkt_data(uint32_t channel)
{
    PAL_DBG(LOG_TAG, "Begin - channel %d", channel);

    return 0;
}

/*
 *Reset bigdata after reading
 *Return success / failure in returning bigdata.
*/
int32_t SpeakerProtectionTFA::reset_blackbox_data()
{
    int32_t ret = TFA_NO_ERR;

    PAL_DBG(LOG_TAG, "Begin");

    // reset bigdata data (exclude keep_max_temperature)
    memset((void *)tfa_bigdata.value, 0, NUM_OF_SPEAKER * (NUM_OF_BIGDATA_ITEM-1) * sizeof(tfa_bigdata.value[MAX_TEMP_L]));

    return ret;
}

/*
 *Assume TFADSP / TFA98xx device are already running in playback ? ready to get message.
 *Set cal_status to keep status active (write if necessary).
 *Remove CalData file or write information to indicate that calibration is not done ever.
 *Send a custom message (e.g. DoCalibration) to enable TFADSP to load the predefined the configuration for calibration.
 *Write sysfs node (1 > /sys/class/tfa/tfa_cal/config) to configure TFA98xx devices for calibration; stop / restart with calibration profile in kernel.
 *Read sysfs node (/sys/class/tfa/tfa_cal/ref_temp) to get board temperature for calibration.
 *Wait 10 msec first. Loop at period of 10 msec (timeout in 200 msec); in a separate thread or not?
 *Read sysfs node (/sys/class/tfa/tfa_cal/config) to check if TFA98xx devices are configured with register setting for calibration.
 *Activate TFADSP to configure the algorithm for calibration.
 *Return calibration success / failure.
*/
int32_t SpeakerProtectionTFA::run_calibration()
{
    int32_t ret = TFA_NO_ERR;
    FILE *fd = NULL;

    if (active_state == false) { // spk. audio session is not active
        PAL_ERR(LOG_TAG, "active_state false");
        return 1;
    }
    if (cal_status == TFA_CAL_ON_GOING) { // calibration is on-going
        PAL_ERR(LOG_TAG, "cal_status is ON");
        return 2;
    }

    fd = fopen(TFA_CAL_STATE_EFS_FILE, "w");
    if (fd) {
        PAL_DBG(LOG_TAG, "write Enabled in %s", TFA_CAL_STATE_EFS_FILE);
        // Enabled : Cal. fail or Not calibrated yet
        fwrite("Enabled", 1, strlen("Enabled"), fd);
        fclose(fd);
    } else {
        PAL_ERR(LOG_TAG, "status fopen error");
    }

    std::thread tfaCalThread(&SpeakerProtectionTFA::Calibration_Thread, this);
    tfaCalThread.detach();

    PAL_DBG(LOG_TAG, "End");

    return ret;
}

/*
 *Calibration: Check whether calibration is running: *Triggered by Audio HAL from Calibration application, periodically (100 msec)
 *Send a message (GetStatusChange; 4 bytes) with: 0x0000808d
 *Read buffer (8 bytes) to get: 2 data (4-byte; event=data[0], status=data[1])
 *Return cal_status (1) if status.b0 is zero (calibration is still running).
 *Write sysfs node (0 > /sys/class/tfa/tfa_cal/config) to reset status.
 *Reset cal_status (calibration is not active).
 *Return cal_status (0) to notify to notify that calibration is done.
*/
uint32_t SpeakerProtectionTFA::get_calibration_status()
{
    int32_t ret = TFA_NO_ERR;
    uint8_t cmd_buf[8] = {0, };
    uint32_t *res_buf;
    uint32_t cmd = GET_STATUS_CHANGE;
    uint32_t status = 0;
    FILE *fd = NULL;
    char str_val[8] = {0, };

    PAL_DBG(LOG_TAG, "Begin");

    if (!cal_status) {
        PAL_ERR(LOG_TAG, "Not calibration state");
        return cal_status;
    }

    memcpy(&cmd_buf[0], (uint8_t *)&cmd, 4);

    ipc_mutex.lock();
    ret = tfa_dsp_msg_write(PARAM_ID_TFADSP_SET_COMMAND, (const uint8_t *)cmd_buf, 4);
    if (ret == TFA_NO_ERR) {
        ret = tfa_dsp_msg_read(cmd_buf, sizeof(cmd_buf));
    }
    ipc_mutex.unlock();

    if (ret != TFA_NO_ERR) {
        PAL_ERR(LOG_TAG, "tfa_dsp_msg_write, read failed %d", ret);
        return cal_status;
    }

    res_buf = (uint32_t *)cmd_buf;
    status = res_buf[1];

    PAL_DBG(LOG_TAG, "event 0x%x, status 0x%x", res_buf[0], res_buf[1]);

    if (!(status & TFADSP_FLAG_CALIBRATION_DONE)) {
        return cal_status;
    }

    PAL_DBG(LOG_TAG, "TFADSP_FLAG_CALIBRATION_DONE");

    cal_suc_p = TFA_CAL_SUCCESS;
    cal_suc_s = TFA_CAL_SUCCESS;

    if (status & TFADSP_FLAG_DAMAGED_SPEAKER_P) {
        PAL_ERR(LOG_TAG, "TFADSP_FLAG_DAMAGED_SPEAKER_P");
        cal_suc_p = TFA_CAL_FAIL;
        cal_suc_s = TFA_CAL_FAIL;
    }
    if (status & TFADSP_FLAG_DAMAGED_SPEAKER_S) {
        PAL_ERR(LOG_TAG, "TFADSP_FLAG_DAMAGED_SPEAKER_S");
        cal_suc_p = TFA_CAL_FAIL;
        cal_suc_s = TFA_CAL_FAIL;
    }

    if (cal_suc_p == TFA_CAL_SUCCESS && cal_suc_s == TFA_CAL_SUCCESS) {
      ret = get_re25c(&cal_val_p, &cal_val_s);
    }

    if (cal_suc_p == TFA_CAL_FAIL || ret != TFA_NO_ERR)
        cal_val_p = get_dummy_cal(TFA_PRIMARY_DEVICE);
    if (cal_suc_s == TFA_CAL_FAIL || ret != TFA_NO_ERR)
        cal_val_s = get_dummy_cal(TFA_SECONDARY_DEVICE);

    if (cal_suc_p == TFA_CAL_SUCCESS && cal_suc_s == TFA_CAL_SUCCESS && ret == TFA_NO_ERR) {
        uint32_t cal_p = 0;
        uint32_t cal_s = 0;
        uint8_t set_re25c_buf[12] = {0, };
        cmd = SET_RE25C_CMD;

        fd = fopen(TFA_CAL_STATE_EFS_FILE, "w");
        if (fd) {
            PAL_DBG(LOG_TAG, "write Disabled in %s", TFA_CAL_STATE_EFS_FILE);
            // Disabled : Cal. success
            fwrite("Disabled", 1, strlen("Disabled"), fd);
            fclose(fd);
        } else {
            PAL_ERR(LOG_TAG, "status fopen error");
        }
        // Send Re25C to tfadsp wrapper in order to fallback to original profile
        cal_p = (cal_val_p*65536)/1000;
        cal_s = (cal_val_s*65536)/1000;
        PAL_DBG(LOG_TAG, "Send Re25C, cal_p 0x%x, cal_s 0x%x", cal_p, cal_s);
        memcpy(&set_re25c_buf[0], (uint8_t *)&cmd, 4);
        memcpy(&set_re25c_buf[4], (uint8_t *)&cal_p, 4);
        memcpy(&set_re25c_buf[8], (uint8_t *)&cal_s, 4);
        tfa_dsp_msg_write(PARAM_ID_TFADSP_SET_RE25C, (const uint8_t *)set_re25c_buf, sizeof(set_re25c_buf));
    }

    if (cal_suc_p == TFA_CAL_SUCCESS && ret == TFA_NO_ERR) {
        sprintf(str_val, "%d", cal_val_p);
    } else {
        sprintf(str_val, "%d", 0);
    }
    fd = fopen(TFA_CAL_RDC_EFS_FILE, "w");
    if (fd) {
        PAL_DBG(LOG_TAG, "rdc : %s", str_val);
        fwrite(str_val, 1, strlen(str_val), fd);
        fclose(fd);
    } else {
        PAL_ERR(LOG_TAG, "rdc fopen error");
    }

    memset(str_val, 0, sizeof(str_val));
    if (cal_suc_s == TFA_CAL_SUCCESS && ret == TFA_NO_ERR) {
        sprintf(str_val, "%d", cal_val_s);
    } else {
        sprintf(str_val, "%d", 0);
    }
    fd = fopen(TFA_CAL_RDC_R_EFS_FILE, "w");
    if (fd) {
        PAL_DBG(LOG_TAG, "rdc_r : %s", str_val);
        fwrite(str_val, 1, strlen(str_val), fd);
        fclose(fd);
    } else {
        PAL_ERR(LOG_TAG, "rdc_r fopen error");
    }

    memset(str_val, 0, sizeof(str_val));
    sprintf(str_val, "%d", cal_temp);
    fd = fopen(TFA_CAL_TEMP_EFS_FILE, "w");
    if (fd) {
        PAL_DBG(LOG_TAG, "temp : %s", str_val);
        fwrite(str_val, 1, strlen(str_val), fd);
        fclose(fd);
    } else {
        PAL_ERR(LOG_TAG, "temp fopen error");
    }

    fd = fopen(TFA_CAL_TEMP_R_EFS_FILE, "w");
    if (fd) {
        PAL_DBG(LOG_TAG, "temp_r : %s", str_val);
        fwrite(str_val, 1, strlen(str_val), fd);
        fclose(fd);
    } else {
        PAL_ERR(LOG_TAG, "temp_r fopen error");
    }

    cal_status = TFA_CAL_IDLE;
    PAL_DBG(LOG_TAG, "Calibration status 0");

    return cal_status;
}

int32_t SpeakerProtectionTFA::get_re25c(uint32_t *mOhm_P, uint32_t *mOhm_S)
{
    int32_t ret = TFA_NO_ERR;
    uint8_t cmd_buf[8] = {0, };
    uint32_t *res_buf;
    uint32_t cmd = GET_RE25C_CMD;

    PAL_DBG(LOG_TAG, "Begin");

    memcpy(&cmd_buf[0], (uint8_t *)&cmd, 4);

    ipc_mutex.lock();
    ret = tfa_dsp_msg_write(PARAM_ID_TFADSP_SET_COMMAND, (const uint8_t *)cmd_buf, 4);
    if (ret == TFA_NO_ERR) {
        ret = tfa_dsp_msg_read(cmd_buf, sizeof(cmd_buf));
    }
    ipc_mutex.unlock();

    if (ret == TFA_NO_ERR) {
        res_buf = (uint32_t *)cmd_buf;

        PAL_DBG(LOG_TAG, "Primary 0x%x, Secondary 0x%x", res_buf[0], res_buf[1]);
        if (res_buf[0] < MAX_RE25C_VALUE) {
            *mOhm_P = (res_buf[0]*1000)/65536;
        } else {
            *mOhm_P = 0;
            cal_suc_p = TFA_CAL_FAIL;
        }
        if (res_buf[1] < MAX_RE25C_VALUE) {
            *mOhm_S = (res_buf[1]*1000)/65536;
        } else {
            *mOhm_S = 0;
            cal_suc_s = TFA_CAL_FAIL;
        }
        PAL_DBG(LOG_TAG, "%d mOhm, %d mOhm", *mOhm_P, *mOhm_S);
    } else {
        *mOhm_P = 0;
        *mOhm_S = 0;
        cal_suc_p = TFA_CAL_FAIL;
        cal_suc_s = TFA_CAL_FAIL;
        PAL_ERR(LOG_TAG, "tfa_dsp_msg_write, read failed %d", ret);
    }

    return ret;
}

int32_t SpeakerProtectionTFA::get_cal_temp()
{
    int32_t ret = 0;
    FILE *fd = NULL;
    char read_buf[10] = {0, };

    // read board temperature
    PAL_DBG(LOG_TAG, "Begin");
    fd = fopen(SYSFS_NODE_REF_TEMP, "r");
    if (fd) {
        if (fread(read_buf, 1, 9, fd) > 0) {
            PAL_DBG(LOG_TAG, "read %s", read_buf);
            ret = atoi(read_buf);
        } else {
            PAL_ERR(LOG_TAG, "fread error");
            ret = TFADSP_DEFAULT_CAL_TEMP;
        }
    } else {
        PAL_ERR(LOG_TAG, "fopen error");
        ret = TFADSP_DEFAULT_CAL_TEMP;
    }

    if (fd)
        fclose(fd);
    PAL_DBG(LOG_TAG, "Board_Temp %d", ret);
    return ret;
}

/*
 *Read R_DC when calibration is done
 *Get device index for the given device.
 *Read status (PASS / FAIL) for the given device, from CalData file.
 *Return ?no_data? (or invalid data, e.g. -1) if FAIL is read for the given device.
 *Return RE_MOHM.
*/
int32_t SpeakerProtectionTFA::get_rdc(uint32_t *mOhm_P, uint32_t *mOhm_S)
{
    int32_t ret = TFA_NO_ERR;
    FILE *fd = NULL;
    char str_cal[8] = {0, };

    PAL_DBG(LOG_TAG, "Begin");

    *mOhm_P = 0;
    *mOhm_S = 0;

    fd = fopen(TFA_CAL_RDC_EFS_FILE, "r");
    if (fd) {
        if (fread(str_cal, 1, sizeof(str_cal), fd) > 0) {
            sscanf(str_cal, "%d", mOhm_P);
        }
        fclose(fd);
    }  else {
        PAL_ERR(LOG_TAG, "%s fopen error", TFA_CAL_RDC_EFS_FILE);
    }
    if (*mOhm_P == 0)
        *mOhm_P = get_dummy_cal(TFA_PRIMARY_DEVICE);
    memset(str_cal, 0, sizeof(str_cal));

    fd = fopen(TFA_CAL_RDC_R_EFS_FILE, "r");
    if (fd) {
        if (fread(str_cal, 1, sizeof(str_cal), fd) > 0) {
            sscanf(str_cal, "%d", mOhm_S);
        }
        fclose(fd);
    } else {
        PAL_ERR(LOG_TAG, "%s fopen error", TFA_CAL_RDC_R_EFS_FILE);
    }

    if (*mOhm_S == 0)
        *mOhm_S = get_dummy_cal(TFA_SECONDARY_DEVICE);
    PAL_DBG(LOG_TAG, "*mOhm_P = %d, *mOhm_S = %d", *mOhm_P, *mOhm_S);
    return ret;
}

/*
 *Read temperature when calibration is done
 *Get device index for the given device.
 *Read status (PASS / FAIL) for the given device, from CalData file.
 *Return ?no_data? (or invalid data, e.g. -1) if FAIL is read for the given device.
 *Return BOARD_TEMP.
*/
void SpeakerProtectionTFA::get_temp(int32_t *temp_l, int32_t *temp_r)
{
    FILE *fd = NULL;
    char str_temp[8] = {0, };

    PAL_DBG(LOG_TAG, "Begin");

    *temp_l = TFADSP_DEFAULT_CAL_TEMP;
    *temp_r = TFADSP_DEFAULT_CAL_TEMP;

    fd = fopen(TFA_CAL_TEMP_EFS_FILE, "r");
    if (fd) {
        if (fread(str_temp, 1, sizeof(str_temp), fd) > 0) {
            sscanf(str_temp, "%d", temp_l);
        }
        fclose(fd);
    } else {
        PAL_ERR(LOG_TAG, "%s fopen error", TFA_CAL_TEMP_EFS_FILE);
    }
    memset(str_temp, 0, sizeof(str_temp));

    fd = fopen(TFA_CAL_TEMP_R_EFS_FILE, "r");
    if (fd) {
        if (fread(str_temp, 1, sizeof(str_temp), fd) > 0) {
            sscanf(str_temp, "%d", temp_r);
        }
        fclose(fd);
    } else {
        PAL_ERR(LOG_TAG, "%s fopen error", TFA_CAL_TEMP_R_EFS_FILE);
    }

    PAL_DBG(LOG_TAG, "*temp_l = %d, *temp_r = %d", *temp_l, *temp_r);
}

/*
 *Surface temperature control: Write TSurf
 *Get device index for the given device and TSurf
 *Return if power state is not active.
 *Wait until TSurf is filled for each device (mono vs. stereo) with channel.
 *Send a message (CustomSetTSurf; 12 bytes) with: 0x00008f01, TSURF_PRIM (4-byte), TSURF_SCND (4-byte; if stereo)
 *Return success / failure in writing surface temperature.
*/
void SpeakerProtectionTFA::set_sknt_control()
{
    uint8_t cmd_buf[12] = {0, };
    uint32_t cmd = CUSTOM_PARAM_SET_TSURF;

    if (surft_left != SSRM_DEFAULT_SPK_TEMP && surft_right != SSRM_DEFAULT_SPK_TEMP) {
		if (tfadsp_state == TFADSP_STATE_ACTIVE && cal_status == TFA_CAL_IDLE) {
		    PAL_DBG(LOG_TAG, "surft_left %d, surft_right %d", surft_left, surft_right);
		    memcpy(&cmd_buf[0], (uint8_t *)&cmd, 4);
		    memcpy(&cmd_buf[4], (uint8_t *)&surft_left, 4);
		    memcpy(&cmd_buf[8], (uint8_t *)&surft_right, 4);
		    tfa_dsp_msg_write(PARAM_ID_TFADSP_SET_SSRM, (const uint8_t *)cmd_buf, sizeof(cmd_buf));
		} else
		    PAL_DBG(LOG_TAG, "tfadsp_state %d, cal_status %d --> Skip", tfadsp_state, cal_status);
        surft_left = SSRM_DEFAULT_SPK_TEMP;
        surft_right = SSRM_DEFAULT_SPK_TEMP;
    } else {
        PAL_DBG(LOG_TAG, "skip to send command as both channel data is not ready");
    }

    return;
}

/*
 *Surface temperature control: Read TSpkr: *Triggered by a separate thread in Goodix routine, periodically (10 sec)
 *Get device index to select the given device.
 *Set DEFAULT_REF_TEMP (25 degC, hard-coded) if power state is not active.
 *Send a message (GetTSpkr; 4 bytes) with: 0x000081a8
 *Read buffer (8 bytes) to get: channel (2) * data (4-byte) (for speaker temperature)
 *Convert to temperature format with / TFA2_FW_T_DATA_SCALE (16384)
 *Write TSpkr data (SPK_TEMP_PRIM, SPK_TEMP_SCND) to TSpkrData file.
 *Return success / failure in reading speaker temperature.
*/
void SpeakerProtectionTFA::get_spkt_data()
{
    int32_t ret = TFA_NO_ERR;
    uint8_t read_buf[8] = {0, };
    uint32_t *res_buf;
    uint32_t cmd = CUSTOM_PARAM_GET_TSPKR;

    rcv_temp = SSRM_DEFAULT_SPK_TEMP;
    spk_temp = SSRM_DEFAULT_SPK_TEMP;

    if (tfadsp_state == TFADSP_STATE_IDLE || cal_status == TFA_CAL_ON_GOING) {
        PAL_DBG(LOG_TAG, "tfadsp_state %d, cal_status %d --> Skip", tfadsp_state, cal_status);
        return;
    }

    memcpy(&read_buf[0], (uint8_t *)&cmd, 4);
    ipc_mutex.lock();
    ret = tfa_dsp_msg_write(PARAM_ID_TFADSP_GET_SSRM, (const uint8_t *)read_buf, 4);
    if (ret == TFA_NO_ERR) {
        memset(read_buf, 0, sizeof(read_buf));
        ret = tfa_dsp_get_param(read_buf, sizeof(read_buf), PARAM_ID_TFADSP_GET_SSRM);
    }
    ipc_mutex.unlock();
    if (ret == TFA_NO_ERR) {
        res_buf = (uint32_t *)read_buf;
        PAL_DBG(LOG_TAG, "raw PriT %d, raw SecT %d", res_buf[0], res_buf[1]);
        if (active_device & TFA_ACTIVE_DEVICE_LEFT)
            rcv_temp = (int)(res_buf[0] / TFA2_FW_T_DATA_SCALE);
        if (active_device & TFA_ACTIVE_DEVICE_RIGHT)
            spk_temp = (int)(res_buf[1] / TFA2_FW_T_DATA_SCALE);
    } else {
        PAL_ERR(LOG_TAG, "tfa_dsp_msg_write, read failed %d", ret);
    }
    PAL_DBG(LOG_TAG, "RcvT %d (in degC), SpkT %d (in degC)", rcv_temp, spk_temp);

    if (rcv_temp > TFA_MAX_SPKT || spk_temp > TFA_MAX_SPKT) {
        PAL_ERR(LOG_TAG, "set default value as it's corrupted temperature");
        rcv_temp = SSRM_DEFAULT_SPK_TEMP;
        spk_temp = SSRM_DEFAULT_SPK_TEMP;
    }

    return;
}

void SpeakerProtectionTFA::load_cal_file()
{
    FILE *fd = NULL;
    char str_cal[8] = {0, };

    PAL_DBG(LOG_TAG, "Begin");

    cal_val_p = 0;
    cal_val_s = 0;

    fd = fopen(TFA_CAL_RDC_EFS_FILE, "r");
    if (fd) {
        if (fread(str_cal, 1, sizeof(str_cal), fd) > 0) {
            sscanf(str_cal, "%d", &cal_val_p);
            PAL_DBG(LOG_TAG, "str_cal = %s, cal_val_p = %d", str_cal, cal_val_p);
        }
        fclose(fd);
    }  else {
        PAL_ERR(LOG_TAG, "%s fopen error", TFA_CAL_RDC_EFS_FILE);
    }
    if (cal_val_p == 0)
        cal_val_p = get_dummy_cal(TFA_PRIMARY_DEVICE);

    fd = fopen(TFA_CAL_RDC_R_EFS_FILE, "r");
    if (fd) {
        if (fread(str_cal, 1, sizeof(str_cal), fd) > 0) {
            sscanf(str_cal, "%d", &cal_val_s);
            PAL_DBG(LOG_TAG, "str_cal = %s, cal_val_s = %d", str_cal, cal_val_s);
        }
        fclose(fd);
    } else {
        PAL_ERR(LOG_TAG, "%s fopen error", TFA_CAL_RDC_R_EFS_FILE);
    }
    if (cal_val_s == 0)
        cal_val_s = get_dummy_cal(TFA_SECONDARY_DEVICE);

    return;
}

void SpeakerProtectionTFA::Calibration_Thread()
{
    uint32_t count = 0;
    std::unique_lock<std::mutex> lck2(cal_mutex);

    uint8_t cmd_buf[12] = {0, };
    uint32_t do_cal = 0x1;
    FILE *fd = NULL;
    char read_buf[10] = {0, };

    PAL_DBG(LOG_TAG, "Begin");

    cal_status = TFA_CAL_ON_GOING; // calibration is on-going

    fd = fopen(SYSFS_NODE_CAL_CONFIG, "w");
    if (fd) {
        char config_buf[2] = {'1', 0};
        fwrite(config_buf, 1, sizeof(config_buf), fd);
        fclose(fd);
        for (int i=0; i < 10; i++) { // polling for 100ms
            usleep(10000);
            fd = fopen(SYSFS_NODE_CAL_CONFIG, "r");
            if (fd) {
                fread(read_buf, 1, 9, fd);
                fclose(fd);
                PAL_DBG(LOG_TAG, "cal_config read : %s", read_buf);
            }
            if (!memcmp(read_buf, "configure", 9))
                break;
        }
    } else {
        PAL_ERR(LOG_TAG, "cal_config fopen_w error");
    }

    cal_temp = get_cal_temp();
    memcpy(&cmd_buf[0], (uint8_t *)&do_cal, 4);
    memcpy(&cmd_buf[4], (uint8_t *)&cal_temp, 4);
    memcpy(&cmd_buf[8], (uint8_t *)&cal_temp, 4);

    tfa_dsp_msg_write(PARAM_ID_TFADSP_CALIBRATE, (const uint8_t *)cmd_buf, sizeof(cmd_buf));

    PAL_DBG(LOG_TAG, "Calibration status checking");

    while (active_state) {
        cal_wait_cond.wait_for(lck2, std::chrono::milliseconds(CAL_STATUS_CHECK_INTERVAL_MS));
        if (active_state) {
            count++;
            PAL_DBG(LOG_TAG, "calibration status check count %d", count);
            get_calibration_status();
            if (!cal_status)
                break;
        }
        if (count >= CAL_STATUS_CHECK_TIMEOUT_COUNT) {
            PAL_ERR(LOG_TAG,"Calibration Timeout Error");
            break;
        }
    }

    fd = fopen(SYSFS_NODE_CAL_CONFIG, "w");
    if (fd) {
        char config_buf[2] = {'0', 0};
        PAL_DBG(LOG_TAG, "Write 0 in tfa_cal/config");
        fwrite(config_buf, 1, sizeof(config_buf), fd);
        fclose(fd);
    } else {
        PAL_ERR(LOG_TAG, "cal_config fopen_w error");
    }

    cal_status = TFA_CAL_IDLE;

    PAL_DBG(LOG_TAG, "End");
}

#ifdef TFADSP_ACTIVATION_THREAD
void SpeakerProtectionTFA::Activate_Tfadsp_Thread()
{
    PAL_DBG(LOG_TAG, "begin");
    activate_tfadsp_thread_running = true;
    activate_tfadsp();
    activate_tfadsp_thread_running = false;
    PAL_DBG(LOG_TAG, "end");
}
#endif

#ifdef TFADSP_LIVEDATA_LOGGING
void SpeakerProtectionTFA::Livedata_Logging_Thread()
{
    int32_t ret = TFA_NO_ERR;
    uint32_t get_memtrack = 0x0000808B;
    uint32_t *pCmd = NULL;
    int32_t read_size = 0;
    FILE *fp_set_memtrack = NULL;
    FILE *fp_memtrack_data = NULL;

    PAL_DBG(LOG_TAG, "begin");
    livedata_logging_thread_running = true;

    fp_set_memtrack = fopen(TFADSP_LIVEDATA_SET_MEMTRACK_FILE, "rb");
    if (!fp_set_memtrack) {
        PAL_ERR(LOG_TAG, "fopen /data/vendor/audio/set_memtrack.bin error");
        goto exit;
    }
    memset(memtrack_buf, 0, TFADSP_LIVEDATA_MEMTRACK_MAX_SIZE);
    read_size = fread(memtrack_buf, sizeof(uint8_t), TFADSP_LIVEDATA_MEMTRACK_MAX_SIZE-8, fp_set_memtrack);
    PAL_DBG(LOG_TAG, "set_memtrack.bin size %d", read_size);
    fclose(fp_set_memtrack);
    if (read_size <= 0)
        goto exit;
    fp_memtrack_data = fopen(TFADSP_LIVEDATA_MEMTRACK_LOGGING_FILE, "wb");
    if (!fp_memtrack_data) {
        PAL_ERR(LOG_TAG, "fopen /data/vendor/audio/memtrack_data.bin error");
        goto exit;
    }

    pCmd = (uint32_t *)memtrack_buf;
    PAL_DBG(LOG_TAG, "tfa_dsp_msg_write 0x%x, 0x%x", pCmd[0], pCmd[1]);
    ret = tfa_dsp_msg_write(PARAM_ID_TFADSP_SET_COMMAND, (const uint8_t *)memtrack_buf, read_size);
    if (ret == TFA_NO_ERR) {
        ret = tfa_dsp_msg_read(memtrack_buf, 16);
    }
    if (ret != TFA_NO_ERR)
        goto exit;

    PAL_DBG(LOG_TAG, "tfa_dsp_msg_read 0x%x, 0x%x", pCmd[0], pCmd[1]);
    fwrite(memtrack_buf, sizeof(uint8_t), 16, fp_memtrack_data);

    while(true) {
        if (livedata_logging_thread_running == false)
            break;

        memcpy(&memtrack_buf[0], (uint8_t *)&get_memtrack, 4);
        ret = tfa_dsp_msg_write(PARAM_ID_TFADSP_SET_COMMAND, (const uint8_t *)memtrack_buf, 4);
        if (ret != TFA_NO_ERR)
            break;
        ret = tfa_dsp_msg_read(memtrack_buf, read_size+8);
        if (ret != TFA_NO_ERR)
            break;
        PAL_DBG(LOG_TAG, "livedata read size %d", read_size+8);
        fwrite(memtrack_buf, sizeof(uint8_t), read_size+8, fp_memtrack_data);

        if (livedata_logging_thread_running == false)
            break;
        usleep(100000); // 100ms
    }

    exit:
        livedata_logging_thread_running = false;
        if (fp_set_memtrack)
            fclose(fp_set_memtrack);
        if (fp_memtrack_data)
            fclose(fp_memtrack_data);
        PAL_DBG(LOG_TAG, "end");
}
#endif // TFADSP_LIVEDATA_LOGGING

void SpeakerProtectionTFA::handle_debug_command(int32_t debug_command)
{
    int32_t dbg_code = 0, dbg_value = 0;

    // e.g.) debug_command = 123456 --> dbg_code = 56, dbg_value = 1234
    dbg_code = (debug_command-TFADSP_DEBUG_NUMBER_MIN)%100;
    dbg_value = (debug_command-TFADSP_DEBUG_NUMBER_MIN)/100;
    PAL_ERR(LOG_TAG, "debug_command %d, dbg_code %d, dbg_value %d", debug_command, dbg_code, dbg_value);

    if (dbg_code == 0) {
        if (dbg_value == 0) { // debug_command = 000
            PAL_ERR(LOG_TAG, "skip_activate_tfadsp is disabled");
            skip_activate_tfadsp = false;
        } else if (dbg_value == 1) { // debug_command = 100
            PAL_ERR(LOG_TAG, "skip_activate_tfadsp is enabled");
            skip_activate_tfadsp = true; // --> bypass tfadsp
        } else if (dbg_value == 2) { // debug_command = 200
            PAL_ERR(LOG_TAG, "Run Calibration!!!");
            run_calibration();
        }
    } else {
        uint8_t cmd_buf[12] = {0, };
        uint32_t cmd = PARAM_ID_TFADSP_DEBUG_CONTROL;
        memcpy(&cmd_buf[0], (uint8_t *)&cmd, 4);
        memcpy(&cmd_buf[4], (uint8_t *)&dbg_code, 4);
        memcpy(&cmd_buf[8], (uint8_t *)&dbg_value, 4);
        tfa_dsp_msg_write(PARAM_ID_TFADSP_SET_COMMAND, (const uint8_t *)cmd_buf, sizeof(cmd_buf));
    }

    return;
}

uint32_t SpeakerProtectionTFA::get_dummy_cal(uint32_t dev_idx)
{
    uint32_t dummy_cal = 0;
    FILE *fd_cal = NULL;

    if (dev_idx == TFA_PRIMARY_DEVICE) {
        dummy_cal = DUMMY_CAL_VALUE;
        fd_cal = fopen(DUMMY_CAL_FILE, "r");
    } else if (dev_idx == TFA_SECONDARY_DEVICE) {
        dummy_cal = DUMMY_CAL_VALUE_R;
        fd_cal = fopen(DUMMY_CAL_FILE_R, "r");
    }
    if (fd_cal) {
        char str_cal[8] = {0, };
        if (fread(str_cal, 1, sizeof(str_cal), fd_cal) > 0) {
            sscanf(str_cal, "%d", &dummy_cal);
        }
        fclose(fd_cal);
    }
    PAL_DBG(LOG_TAG, "dev_idx %d, dummy_cal %d", dev_idx, dummy_cal);
    return dummy_cal;
}

void SpeakerProtectionTFA::disconnectFeandBe(std::vector<int> pcmDevIds,
                                         std::string backEndName)
{
    std::ostringstream disconnectCtrlName;
    std::ostringstream disconnectCtrlNameBe;
    struct mixer_ctl *disconnectCtrl = NULL;
    struct mixer_ctl *beMetaDataMixerCtrl = nullptr;
    struct agmMetaData deviceMetaData(nullptr, 0);
    uint32_t devicePropId[] = { 0x08000010, 2, 0x2, 0x5 };
    std::vector <std::pair<int, int>> emptyKV;
    int ret = 0;

    emptyKV.clear();

    SessionAlsaUtils::getAgmMetaData(emptyKV, emptyKV,
                    (struct prop_data *)devicePropId, deviceMetaData);
    if (!deviceMetaData.size) {
        ret = -ENOMEM;
        PAL_ERR(LOG_TAG, "Error: %d, Device metadata is zero", ret);
        goto exit;
    }

    disconnectCtrlNameBe<< backEndName << " metadata";
    beMetaDataMixerCtrl = mixer_get_ctl_by_name(virtMixer, disconnectCtrlNameBe.str().data());
    if (!beMetaDataMixerCtrl) {
        ret = -EINVAL;
        PAL_ERR(LOG_TAG, "Error: %d, invalid mixer control %s", ret, backEndName.c_str());
        goto exit;
    }

    disconnectCtrlName << "PCM" << pcmDevIds.at(0) << " disconnect";
    disconnectCtrl = mixer_get_ctl_by_name(virtMixer, disconnectCtrlName.str().data());
    if (!disconnectCtrl) {
        ret = -EINVAL;
        PAL_ERR(LOG_TAG, "Error: %d, invalid mixer control: %s", ret, disconnectCtrlName.str().data());
        goto exit;
    }
    ret = mixer_ctl_set_enum_by_string(disconnectCtrl, backEndName.c_str());
    if (ret) {
        PAL_ERR(LOG_TAG, "Error: %d, Mixer control %s set with %s failed", ret,
        disconnectCtrlName.str().data(), backEndName.c_str());
    }

    if (deviceMetaData.size) {
        ret = mixer_ctl_set_array(beMetaDataMixerCtrl, (void *)deviceMetaData.buf,
                    deviceMetaData.size);
        free(deviceMetaData.buf);
        deviceMetaData.buf = nullptr;
    } else {
        PAL_ERR(LOG_TAG, "Error: %d, Device Metadata not cleaned up", ret);
        goto exit;
    }

exit:
    return;
}

/*
 * Function to trigger Processing mode.
 * The parameter that it accepts are below:
 * true - Start Processing Mode
 * false - Stop Processing Mode
 */
int32_t SpeakerProtectionTFA::spkrProtProcessingMode(bool flag)
{
    int ret = 0, dir = TX_HOSTLESS;
    bool isTxFeandBeConnected = true;
    struct pal_device device;

    struct pal_stream_attributes sAttr;
    std::shared_ptr<ResourceManager> rm;
    std::shared_ptr<Device> dev = nullptr;
    std::string backEndName;

    PAL_DBG(LOG_TAG, "Enter: %s, Flag %d", __func__, flag);
    deviceMutex.lock();

    rm = ResourceManager::getInstance();
    if (!rm) {
        PAL_ERR(LOG_TAG, "Failed to get resource manager instance");
        goto exit;
    }

    memset(snd_device_name_vi, 0, MAX_DEVICE_NAME_LEN);
    memset(snd_device_name_sp, 0, MAX_DEVICE_NAME_LEN);

    dev = Device::getInstance(&mDeviceAttr, rm);
    dev->getCurrentSndDevName(snd_device_name_sp);

    // PAL_DEVICE_OUT_HANDSET:2, PAL_DEVICE_OUT_SPEAKER:3
    PAL_DBG(LOG_TAG, "mDeviceAttr.id %d, snd_device_name_sp %s", mDeviceAttr.id, snd_device_name_sp);
    if (strstr(snd_device_name_sp, "left"))
        active_device = TFA_ACTIVE_DEVICE_LEFT;
    else if (strstr(snd_device_name_sp, "right"))
        active_device = TFA_ACTIVE_DEVICE_RIGHT;
    else
        active_device = (TFA_ACTIVE_DEVICE_LEFT | TFA_ACTIVE_DEVICE_RIGHT);

    rm->getDeviceInfo(PAL_DEVICE_IN_VI_FEEDBACK, PAL_STREAM_PROXY, "", &vi_device);

    strlcpy(snd_device_name_vi, vi_device.sndDevName.c_str(), DEVICE_NAME_MAX_SIZE);
    PAL_DBG(LOG_TAG, "get the audio route %s", snd_device_name_vi);

    if (flag) {
        ret = viTxDeviceSetup();
    } else {
        if (txPcm) {
            struct audio_route *audioRoute = NULL;
            device.id = PAL_DEVICE_IN_VI_FEEDBACK;

            ret = rm->getAudioRoute(&audioRoute);
            if (0 != ret) {
                PAL_ERR(LOG_TAG, "Failed to get the audio_route address status %d", ret);
                goto exit;
            }

            rm->getBackendName(device.id, backEndName);
            if (!strlen(backEndName.c_str())) {
                PAL_ERR(LOG_TAG, "Failed to obtain tx backend name for %d", device.id);
                goto exit;
            }
            PAL_DBG(LOG_TAG, "pcm_stop txPcm");
            pcm_stop(txPcm);
            if (pcmDevIdTx.size() != 0) {
                if (isTxFeandBeConnected) {
                    disconnectFeandBe(pcmDevIdTx, backEndName);
                }
                sAttr.type = PAL_STREAM_LOW_LATENCY;
                sAttr.direction = PAL_AUDIO_INPUT_OUTPUT;
                rm->freeFrontEndIds(pcmDevIdTx, sAttr, dir);
                pcmDevIdTx.clear();
            }

            pcm_close(txPcm);
            disableDevice(audioRoute, snd_device_name_vi);
            txPcm = NULL;
        }
    }

exit:
    deviceMutex.unlock();

    PAL_DBG(LOG_TAG, "Exit: %s", __func__);
    return ret;
}

int SpeakerProtectionTFA::viTxDeviceSetup()
{
    int ret = 0, dir = TX_HOSTLESS, flags, viParamId =0;
    std::shared_ptr<ResourceManager> rm;
    uint8_t* payload = NULL;
    uint32_t devicePropId[] = {0x08000010, 1, 0x2};
    bool isTxFeandBeConnected = true;
    size_t payloadSize = 0;
    struct pal_device device;
    struct pal_channel_info ch_info;
    struct pal_stream_attributes sAttr;
    struct pcm_config config;
    struct mixer_ctl *connectCtrl = NULL;
    struct audio_route *audioRoute = NULL;
    struct agmMetaData deviceMetaData(nullptr, 0);
    struct mixer_ctl *beMetaDataMixerCtrl = nullptr;
    std::string backEndName;
    std::vector <std::pair<int, int>> keyVector;
    std::vector <std::pair<int, int>> calVector;
    std::ostringstream connectCtrlNameBeVI;
    std::ostringstream connectCtrlName;
    struct pal_device rxDevAttr;

    PAL_DBG(LOG_TAG, "Enter");
    rm = ResourceManager::getInstance();
    if (!rm) {
        PAL_ERR(LOG_TAG, "Failed to get resource manager instance");
        goto exit;
    }

    memset(&device, 0, sizeof(device));
    memset(&sAttr, 0, sizeof(sAttr));
    memset(&config, 0, sizeof(config));

    keyVector.clear();
    calVector.clear();

    // Configure device attribute
    if (vi_device.channels > 1) {
        ch_info.channels = CHANNELS_2;
        ch_info.ch_map[0] = PAL_CHMAP_CHANNEL_FL;
        ch_info.ch_map[1] = PAL_CHMAP_CHANNEL_FR;
    }
    else {
        ch_info.channels = CHANNELS_1;
        ch_info.ch_map[0] = PAL_CHMAP_CHANNEL_FR;
    }

    rm->getChannelMap(&(ch_info.ch_map[0]), vi_device.channels);
    ch_info.channels = vi_device.channels;

    if (mDeviceAttr.id == PAL_DEVICE_OUT_HANDSET)
        ch_info.ch_map[0] = PAL_CHMAP_CHANNEL_FL;

    switch (vi_device.channels) {
        case 1 :
            ch_info.channels = CHANNELS_1;
        break;
        case 2 :
            ch_info.channels = CHANNELS_2;
        break;
        case 4 :
            ch_info.channels = CHANNELS_4;
        break;
        default:
            PAL_DBG(LOG_TAG, "Unsupported channel. Set default as 2");
            ch_info.channels = CHANNELS_2;
        break;
    }

    if (mDeviceAttr.id == PAL_DEVICE_OUT_HANDSET)
        ch_info.ch_map[0] = PAL_CHMAP_CHANNEL_FL;

    this->Device::getDeviceAttributes(&rxDevAttr);
    vi_device.samplerate = rxDevAttr.config.sample_rate;
    device.config.ch_info = ch_info;
    device.config.sample_rate = vi_device.samplerate;
    device.config.bit_width = vi_device.bit_width;
    device.config.aud_fmt_id = rm->getAudioFmt(vi_device.bit_width);

    PAL_DBG(LOG_TAG, "vi_device channels %d, sample_rate %d, bit_width %d",
        ch_info.channels, vi_device.samplerate, vi_device.bit_width);

    config.rate = vi_device.samplerate;
    config.period_size = DEFAULT_PERIOD_SIZE;
    config.period_count = DEFAULT_PERIOD_COUNT;
    config.start_threshold = 0;
    config.stop_threshold = INT_MAX;
    config.silence_threshold = 0;

    // Setup TX path
    device.id = PAL_DEVICE_IN_VI_FEEDBACK;
    ret = rm->getAudioRoute(&audioRoute);
    if (0 != ret) {
        PAL_ERR(LOG_TAG, "Failed to get the audio_route address status %d", ret);
        goto exit;
    }

    rm->getBackendName(device.id, backEndName);
    if (!strlen(backEndName.c_str())) {
        PAL_ERR(LOG_TAG, "Failed to obtain tx backend name for %d",
                device.id);
        goto exit;
    }

    PayloadBuilder::getDeviceKV(device.id, keyVector);
    if (0 != ret) {
        PAL_ERR(LOG_TAG, "Failed to obtain device KV for %d", device.id);
        goto exit;
    }

    // Enable the VI module
    switch (vi_device.channels) {
        case 1 :
             if (mDeviceAttr.id == PAL_DEVICE_OUT_HANDSET)
                  calVector.push_back(std::make_pair(SPK_PRO_VI_MAP, LEFT_SPKR));
             else
                  calVector.push_back(std::make_pair(SPK_PRO_VI_MAP, RIGHT_SPKR));
        break;
        case 2 :
        case 4 :
            calVector.push_back(std::make_pair(SPK_PRO_VI_MAP, STEREO_SPKR));
        break;
        default :
            PAL_ERR(LOG_TAG, "Unsupported channel");
            goto exit;
    }

    SessionAlsaUtils::getAgmMetaData(keyVector, calVector,
            (struct prop_data *)devicePropId, deviceMetaData);
    if (!deviceMetaData.size) {
        PAL_ERR(LOG_TAG, "VI device metadata is zero");
        ret = -ENOMEM;
        goto exit;
    }

    connectCtrlNameBeVI<< backEndName << " metadata";
    beMetaDataMixerCtrl = mixer_get_ctl_by_name(virtMixer,
                                connectCtrlNameBeVI.str().data());
    if (!beMetaDataMixerCtrl) {
        PAL_ERR(LOG_TAG, "invalid mixer control for VI : %s",
                                            backEndName.c_str());
        ret = -EINVAL;
        goto exit;
    }

    if (!deviceMetaData.size) {
        PAL_ERR(LOG_TAG, "Device Metadata not set for TX path");
        ret = -EINVAL;
        goto exit;
    }

    ret = mixer_ctl_set_array(beMetaDataMixerCtrl, (void*)deviceMetaData.buf,
                deviceMetaData.size);
    free(deviceMetaData.buf);
    deviceMetaData.buf = nullptr;

    //ret = SessionAlsaUtils::setDeviceMediaConfig(rm, backEndName, &device);
    ret = Device::setMediaConfig(rm, backEndName, &device);
    if (ret) {
        PAL_ERR(LOG_TAG, "setDeviceMediaConfig for feedback device failed");
        goto exit;
    }

    /* Retrieve Hostless PCM device id */
    sAttr.type = PAL_STREAM_LOW_LATENCY;
    sAttr.direction = PAL_AUDIO_INPUT_OUTPUT;
    dir = TX_HOSTLESS;
    pcmDevIdTx = rm->allocateFrontEndIds(sAttr, dir);
    if (pcmDevIdTx.size() == 0) {
        PAL_ERR(LOG_TAG, "allocateFrontEndIds failed");
        ret = -ENOSYS;
        goto exit;
    }

    connectCtrlName << "PCM" << pcmDevIdTx.at(0) << " connect";
    connectCtrl = mixer_get_ctl_by_name(virtMixer, connectCtrlName.str().data());
    if (!connectCtrl) {
        PAL_ERR(LOG_TAG, "invalid mixer control: %s", connectCtrlName.str().data());
        ret = TFA_ERR_MIXER;
        goto free_fe;
    }

    ret = mixer_ctl_set_enum_by_string(connectCtrl, backEndName.c_str());
    if (ret) {
        PAL_ERR(LOG_TAG, "Mixer control %s set with %s failed: %d",
        connectCtrlName.str().data(), backEndName.c_str(), ret);
        ret = TFA_ERR_MIXER;
        goto free_fe;
    }

    isTxFeandBeConnected = true;

    switch (vi_device.bit_width) {
        case 32 :
            config.format = PCM_FORMAT_S32_LE;
        break;
        case 24 :
            config.format = PCM_FORMAT_S24_LE;
        break;
        case 16:
            config.format = PCM_FORMAT_S16_LE;
        break;
        default:
            PAL_DBG(LOG_TAG, "Unsupported bit width. Set default as 16");
            config.format = PCM_FORMAT_S16_LE;
        break;
    }

    flags = PCM_IN;
    txPcm = pcm_open(rm->getVirtualSndCard(), pcmDevIdTx.at(0), flags, &config);
    if (!txPcm) {
        PAL_ERR(LOG_TAG, "txPcm open failed");
        ret = TFA_ERR_MIXER;
        goto free_fe;
    }

    if (!pcm_is_ready(txPcm)) {
        PAL_ERR(LOG_TAG, "txPcm open not ready");
        ret = TFA_ERR_MIXER;
        goto err_pcm;
    }

    enableDevice(audioRoute, snd_device_name_vi);
    PAL_DBG(LOG_TAG, "pcm start for TX");
    if (pcm_start(txPcm) < 0) {
        PAL_ERR(LOG_TAG, "pcm start failed for TX path");
        ret = TFA_ERR_MIXER;
        goto err_pcm;
    }

    goto exit;

err_pcm:
    if (pcmDevIdTx.size() != 0) {
        if (isTxFeandBeConnected) {
            disconnectFeandBe(pcmDevIdTx, backEndName);
        }
        rm->freeFrontEndIds(pcmDevIdTx, sAttr, dir);
        pcmDevIdTx.clear();
    }
    if (txPcm) {
        pcm_close(txPcm);
        disableDevice(audioRoute, snd_device_name_vi);
        txPcm = NULL;
    }
    goto exit;

free_fe:
    if (pcmDevIdTx.size() != 0) {
        if (isTxFeandBeConnected) {
            disconnectFeandBe(pcmDevIdTx, backEndName);
        }
        rm->freeFrontEndIds(pcmDevIdTx, sAttr, dir);
        pcmDevIdTx.clear();
    }

exit:
    PAL_DBG(LOG_TAG, "Exit %d", ret);
    return ret;
}

SpeakerFeedbackTFA::SpeakerFeedbackTFA(struct pal_device *device,
                                std::shared_ptr<ResourceManager> Rm):Device(device, Rm)
{
    struct pal_device_info devinfo = {};

    memset(&mDeviceAttr, 0, sizeof(struct pal_device));
    memcpy(&mDeviceAttr, device, sizeof(struct pal_device));
    rm = Rm;
    rm->getDeviceInfo(mDeviceAttr.id, PAL_STREAM_PROXY, mDeviceAttr.custom_config.custom_key, &devinfo);
}

SpeakerFeedbackTFA::~SpeakerFeedbackTFA()
{
}

int32_t SpeakerFeedbackTFA::start()
{
    PAL_DBG(LOG_TAG2, "Feedback start\n");

    Device::start();

    return 0;
}

int32_t SpeakerFeedbackTFA::stop()
{
    PAL_DBG(LOG_TAG2, "Feedback stop\n");

    Device::stop();
    return 0;
}

std::shared_ptr<Device> SpeakerFeedbackTFA::getInstance(struct pal_device *device,
                                                     std::shared_ptr<ResourceManager> Rm)
{
    PAL_DBG(LOG_TAG2, "Feedback getInstance\n");
    if (!obj) {
        std::shared_ptr<Device> sp(new SpeakerFeedbackTFA(device, Rm));
        obj = sp;
    }
    return obj;
}

std::shared_ptr<Device> SpeakerFeedbackTFA::getObject()
{
    return obj;
}
#endif
