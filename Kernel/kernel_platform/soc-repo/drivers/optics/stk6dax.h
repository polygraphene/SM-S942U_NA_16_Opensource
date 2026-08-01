/*
 *
 * $Id: stk6dax.h
 *
 * Copyright (C) 2012~2018 Bk, sensortek Inc.
 *
 * This file is subject to the terms and conditions of the GNU General Public
 * License.  See the file COPYING in the main directory of this archive for
 * more details.
 *
 */

#ifndef __STK6DAX_H__
#define __STK6DAX_H__

#if IS_ENABLED(CONFIG_SENSORS_FLICKER_SELF_TEST)
#include "flicker_test.h"
#endif

#include "common_define.h"
#include "stk6dax_ver.h"

#define STK6DAX_DEV_NAME         "STK6DAX"
//#define ALS_NAME               "lightsensor-level"
#define MODULE_NAME_ALS		 "als_rear"
#define APS_TAG                  "[ALS/PS] "
#define APS_FUN(f)               printk(KERN_INFO APS_TAG" %s\n", __FUNCTION__)
#define APS_ERR(fmt, args...)    printk(KERN_ERR APS_TAG" %s %d: "fmt"\n", __FUNCTION__, __LINE__, ##args)
#define APS_LOG(fmt, args...)    printk(KERN_INFO APS_TAG" %s %d: "fmt"\n", __FUNCTION__, __LINE__, ##args)
#define APS_DBG(fmt, args...)    printk(KERN_INFO APS_TAG" %s %d: "fmt"\n", __FUNCTION__, __LINE__, ##args)

/* Driver Settings */
#define STK_ALS_ENABLE
// #define STK_ALS_CALI
#define STK_FIFO_ENABLE
#define STK_ALS_HAGC
// #define STK_CHK_XFLG
#define STK_CHK_CLK_SRC
#define CONFIG_AMS_ALS_COMPENSATION_FOR_AUTO_BRIGHTNESS
#define CONFIG_AMS_ALWAYS_ON_MODE_FOR_AUTO_BRIGHTNESS

#ifdef STK_FIFO_ENABLE
	// #define STK_FIFO_DATA_SW_SUMMATION
	#define STK_FFT_FLICKER
	#ifdef STK_FFT_FLICKER
		#define SEC_FFT_FLICKER_1024
	#endif
#endif

/* Define Register Map */
#define STK6DAX_REG_STATE                   0x00
#define STK6DAX_REG_ALS01_DGAIN             0x01
#define STK6DAX_REG_ALS23_DGAIN             0x02
#define STK6DAX_REG_IT1                     0x03
#define STK6DAX_REG_IT2                     0x04
#define STK6DAX_REG_WAIT1                   0x05
#define STK6DAX_REG_WAIT2                   0x06
#define STK6DAX_REG_MODE_SET1               0x07
#define STK6DAX_REG_THDH1_ALS               0x0A
#define STK6DAX_REG_THDH2_ALS               0x0B
#define STK6DAX_REG_THDL1_ALS               0x0C
#define STK6DAX_REG_THDL2_ALS               0x0D
#define STK6DAX_REG_ALS_IT_EXT              0x0E
#define STK6DAX_REG_FLAG                    0x10
#define STK6DAX_REG_DATA1_ALS0              0x11
#define STK6DAX_REG_DATA2_ALS0              0x12
#define STK6DAX_REG_DATA1_ALS1              0x13
#define STK6DAX_REG_DATA2_ALS1              0x14
#define STK6DAX_REG_DATA1_ALS2              0x15
#define STK6DAX_REG_DATA2_ALS2              0x16
#define STK6DAX_REG_DATA1_ALS3              0x17
#define STK6DAX_REG_DATA2_ALS3              0x18
#define STK6DAX_REG_DATA_DG_FLAG            0x19
#define STK6DAX_REG_DATA_ALS23_DG           0x1A
#define STK6DAX_REG_DATA_ALS01_DG           0x1B
#define STK6DAX_REG_DATA_AGC_FLAG           0x1C
#define STK6DAX_REG_DATA_AG_STATE           0x1D
#define STK6DAX_REG_DATA_PD_REDUCE          0x1E
#define STK6DAX_REG_DATA_ALS0_PD2IN1        0x1F
#define STK6DAX_REG_PID                     0x3E
#define STK6DAX_REG_FIFO1                   0x60
#define STK6DAX_REG_FIFO1_WM_LV             0x61
#define STK6DAX_REG_FIFO2_WM_LV             0x62
#define STK6DAX_REG_FIFO_INT                0x63
#define STK6DAX_REG_FIFO_FCNT1              0x64
#define STK6DAX_REG_FIFO_FCNT2              0x65
#define STK6DAX_REG_FIFO_OUT                0x66
#define STK6DAX_REG_FIFO_FLAG               0x67
#define STK6DAX_REG_FIFO_STA_SEL            0x68
#define STK6DAX_REG_AGC1                    0x6A
#define STK6DAX_REG_AGC2                    0x6B
#define STK6DAX_REG_AGC_SET1                0x6C
#define STK6DAX_REG_AGC_SET2                0x6D
#define STK6DAX_REG_SOFT_RESET              0x80
#define STK6DAX_REG_PD                      0x92
#define STK6DAX_REG_MODE_SET2               0xA5
#define STK6DAX_REG_XFLAG                   0xA6
#define STK6DAX_REG_ALS_AGAIN               0xDB

/* Define state reg */
#define STK6DAX_STATE_EN_WAIT_SHIFT            2
#define STK6DAX_STATE_EN_ALS_SHIFT             1
#define STK6DAX_STATE_EN_FSM_RESTART_MASK      0x10
#define STK6DAX_STATE_EN_WAIT_MASK             0x04
#define STK6DAX_STATE_EN_ALS_MASK              0x02

/* Define ALS DGAIN reg */
#define STK6DAX_ALS2_DGAIN_SHIFT        4
#define STK6DAX_ALS1_DGAIN_SHIFT        0
#define STK6DAX_ALS0_DGAIN_SHIFT        4
#define STK6DAX_ALS2_DGAIN_MASK         0x70
#define STK6DAX_ALS1_DGAIN_MASK         0x07
#define STK6DAX_ALS0_DGAIN_MASK         0x70

/* Define mode set reg */
#define STK6DAX_INT_ALS_SHIFT           3
#define STK6DAX_INT_ALS_MASK            0x08
#define STK6DAX_INT_THD_DG_EN_MASK      0x80
#define STK6DAX_INT_THD_DG_MASK         0x70

/* Define flag reg */
#define STK6DAX_FLG_ALSDR_SHIFT         7
#define STK6DAX_FLG_ALSINT_SHIFT        5
#define STK6DAX_FLG_ALSSAT_SHIFT        2

#define STK6DAX_FLG_ALSDR_MASK          0x80
#define STK6DAX_FLG_ALSINT_MASK         0x20
#define STK6DAX_FLG_ALSSAT_MASK         0x04

/* Define ALS parameters */
#define STK6DAX_ALS_PRS1                0x00
#define STK6DAX_ALS_PRS2                0x01
#define STK6DAX_ALS_PRS4                0x02
#define STK6DAX_ALS_PRS8                0x03

#define STK6DAX_ALS_DGAIN1              0x00
#define STK6DAX_ALS_DGAIN4              0x01
#define STK6DAX_ALS_DGAIN16             0x02
#define STK6DAX_ALS_DGAIN64             0x03
#define STK6DAX_ALS_DGAIN128            0x04
#define STK6DAX_ALS_DGAIN256            0x05
#define STK6DAX_ALS_DGAIN512            0x06
#define STK6DAX_ALS_DGAIN1024           0x07
#define STK6DAX_ALS_DGAIN_MASK          0x07

#define STK6DAX_ALS_FIFO_AG_2           0x00
#define STK6DAX_ALS_FIFO_AG_1           0x01
#define STK6DAX_ALS_FIFO_AG_0_5         0x02
#define STK6DAX_ALS_FIFO_AG_0_25        0x03
#define STK6DAX_ALS_FIFO_AG_0_125       0x04
#define STK6DAX_ALS_FIFO_AG_0_0625      0x05

#define STK6DAX_ALS_CI_2_0              0x00
#define STK6DAX_ALS_CI_1_0              0x01
#define STK6DAX_ALS_CI_0_5              0x02

#define STK6DAX_ALS_PD_REDUCE_DIS       0x00
#define STK6DAX_ALS_PD_REDUCE_LV1       0x01
#define STK6DAX_ALS_PD_REDUCE_LV2       0x02

#define STK6DAX_ALS_IT25                0x3E8
#define STK6DAX_ALS_IT40              	0x640
#define STK6DAX_ALS_IT50                0x7D0
#define STK6DAX_ALS_IT100               0xFA0
#define STK6DAX_ALS_IT200               0x1F40
#define STK6DAX_ALS_IT1_MASK            0x3F

#define STK6DAX_ALS_IT_EXT_MASK        	0x3F

#define STK6DAX_WAIT20                  0x320
#define STK6DAX_WAIT50                  0x7D0
#define STK6DAX_WAIT100                 0xFA0

#define STK6DAX_FLG_ALS3_DG_MASK        0x08
#define STK6DAX_FLG_ALS2_DG_MASK        0x04
#define STK6DAX_FLG_ALS1_DG_MASK        0x02
#define STK6DAX_FLG_ALS0_DG_MASK        0x01

#define STK6DAX_ALS3_AGC_DG_MASK        0x07
#define STK6DAX_ALS2_AGC_DG_MASK        0x70
#define STK6DAX_ALS1_AGC_DG_MASK        0x07
#define STK6DAX_ALS0_AGC_DG_MASK        0x70

#define STK6DAX_FLG_ALS3_AGC_MASK       0x08
#define STK6DAX_FLG_ALS2_AGC_MASK       0x04
#define STK6DAX_FLG_ALS1_AGC_MASK       0x02
#define STK6DAX_FLG_ALS0_AGC_MASK       0x01

#define STK6DAX_ALS3_AGC_AG_MASK        0x03
#define STK6DAX_ALS2_AGC_AG_MASK        0x0C
#define STK6DAX_ALS1_AGC_AG_MASK        0x30
#define STK6DAX_ALS0_AGC_AG_MASK        0xC0

#define STK6DAX_ALS3_AGC_PD_MASK        0xC0
#define STK6DAX_ALS2_AGC_PD_MASK        0x30
#define STK6DAX_ALS1_AGC_PD_MASK        0x0C
#define STK6DAX_ALS0_AGC_PD_MASK        0x03

#define STK6DAX_ALS0_AGC_PD2IN1_MASK    0x80

#define STK6DAX_ALS_AGC_PDMODE_MASK     0xC0
#define STK6DAX_ALS_AGC_PDMODE0         0x00
#define STK6DAX_ALS_AGC_PDMODE1         0x01
#define STK6DAX_ALS_AGC_PDMODE2         0x02
#define STK6DAX_ALS_AGC_PDMODE3         0x03
#define STK6DAX_ALS_AGC_PDMODE_SHIFT    6

#define STK6DAX_ALS0_AGC_SEL_MASK       0xC0
#define STK6DAX_ALS1_AGC_SEL_MASK       0x30
#define STK6DAX_ALS2_AGC_SEL_MASK       0x0C
#define STK6DAX_ALS3_AGC_SEL_MASK       0x03

#define STK6DAX_ALS3_AGC_JUDGE_EN       0x80
#define STK6DAX_ALS2_AGC_JUDGE_EN       0x40
#define STK6DAX_ALS1_AGC_JUDGE_EN       0x20
#define STK6DAX_ALS0_AGC_JUDGE_EN       0x10

#define STK6DAX_TYPE_ALS0               0
#define STK6DAX_TYPE_ALS1               1
#define STK6DAX_TYPE_ALS2               2
#define STK6DAX_TYPE_ALS3               3
#define STK6DAX_TYPE_MAX                4

#define STK6DAX_ALS_DR_INT_EN           0x01

/** sw reset value */
#define STK_STK6DAX_SWRESET             0x00

/** Off to idle time */
#define STK6DAX_OFF_TO_IDLE_MS          10  //ms

/** ALS threshold */
#define STK6DAX_ALS_THD_ADJ             0.05
#define STK6DAX_NUM_AXES                3
#define STK6DAX_MAX_MIN_DIFF            200
#define STK6DAX_LT_N_CT                 1700
#define STK6DAX_HT_N_CT                 2200

#define STK6DAX_ALS_DATA_READY_TIME     60
#define STK6DAX_ALS_THRESHOLD           30

#define STK6DAX_ALS_SUMMATION_CNT       51

#ifdef STK_ALS_CALI
	#define STK6DAX_ALS_CALI_DATA_READY_US  55000000
	#define STK6DAX_ALS_CALI_TARGET_LUX     500
#endif

#ifdef STK_UV_CALI
	#define STK6DAX_UV_CALI_TARGET          10
#endif

#define STK_FLICKER_IT                      0x10
#define STK_FLICKER_EXT_IT                  0x0C

#ifdef STK_FIFO_ENABLE
	#define STK_FIFO_DATA_BUFFER_LEN            1024
	#define STK_FIFO_I2C_READ_FRAME             30//get fifo data one time
	#define STK_FIFO_I2C_READ_FRAME_BUF_SIZE	STK_FIFO_I2C_READ_FRAME * 12
	#define STK_FIFO_I2C_READ_FRAME_TARGET      85

	#ifdef STK_FFT_FLICKER
		#define FFT_BLOCK_SIZE 128
		#define FFT_BUF_SIZE 1024
	#endif

    #define STK6DAX_FIFO_SEL_ALS0                   0x00
    #define STK6DAX_FIFO_SEL_ALS1                   0x01
    #define STK6DAX_FIFO_SEL_ALS2                   0x02
    #define STK6DAX_FIFO_SEL_ALS3                   0x03
    #define STK6DAX_FIFO_SEL_ALS02                  0x04
    #define STK6DAX_FIFO_SEL_ALS13                  0x05
    #define STK6DAX_FIFO_SEL_ALS0123                0x06
    #define STK6DAX_FIFO_SEL_STA0_ALS0              0x07
    #define STK6DAX_FIFO_SEL_STA2_ALS2              0x08
    #define STK6DAX_FIFO_SEL_STA02_ALS02            0x09
    #define STK6DAX_FIFO_SEL_STA1_ALS1_ALS3         0x0A
    #define STK6DAX_FIFO_SEL_STA012_ALS0123         0x0B
    #define STK6DAX_FIFO_SEL_BGIR_STA0_ALS0         0x0C
    #define STK6DAX_FIFO_SEL_BGIR_STA02_ALS02       0x0D
    #define STK6DAX_FIFO_SEL_BGIR_STA012_ALS0123    0x0E
    #define STK6DAX_FIFO_SEL_MASK                   0x0F

    #define STK6DAX_FIFO_MODE_OFF               0x00
    #define STK6DAX_FIFO_MODE_BYPASS            0x20
    #define STK6DAX_FIFO_MODE_NORMAL            0x40
    #define STK6DAX_FIFO_MODE_STREAM            0x60

    #define STK6DAX_FOVR_EN_MASK                0x04
    #define STK6DAX_FWM_EN_MASK                 0x02
    #define STK6DAX_FFULL_EN_MASK               0x01

    #define STK6DAX_FLG_FIFO_OVR_MASK           0x04
    #define STK6DAX_FLG_FIFO_WM_MASK            0x02
    #define STK6DAX_FLG_FIFO_FULL_MASK          0x01
#endif

#define STK_ALSPS_TIMER_MS                      90

#define STK6DAX_CALI_FILE               "/persist/sensors/stkalpscali.conf"
#define STK_CHANNEL_NUMBER              3
#define STK_CHANNEL_OFFSET              3
#define STK_CHANNEL_GOLDEN              10

#define STK6DAX_REG_READ(stk_data, reg, val)                    ((stk_data)->bops->read((stk_data)->bus_idx, reg, val))
#define STK6DAX_REG_WRITE(stk_data, reg, val)                   ((stk_data)->bops->write((stk_data)->bus_idx, reg, val))
#define STK6DAX_REG_WRITE_BLOCK(stk_data, reg, val, len)        ((stk_data)->bops->write_block((stk_data)->bus_idx, reg, val, len))
#define STK6DAX_REG_READ_MODIFY_WRITE(stk_data, reg, val, mask) ((stk_data)->bops->read_modify_write((stk_data)->bus_idx, reg, val, mask))
#define STK6DAX_REG_BLOCK_READ(stk_data, reg, count, buf)       ((stk_data)->bops->read_block((stk_data)->bus_idx, reg, count, buf))

#define STK6DAX_TIMER_REGISTER(stk_data, t_info)                ((stk_data)->tops->register_timer(t_info))
#define STK6DAX_TIMER_START(stk_data, t_info)                   ((stk_data)->tops->start_timer(t_info))
#define STK6DAX_TIMER_STOP(stk_data, t_info)                    ((stk_data)->tops->stop_timer(t_info))
#define STK6DAX_TIMER_REMOVE(stk_data, t_info)                  ((stk_data)->tops->remove(t_info))
#define STK6DAX_TIMER_BUSY_WAIT(stk_data, min, max, mode)       ((stk_data)->tops->busy_wait(min, max, mode))

#define STK6DAX_GPIO_IRQ_REGISTER(stk_data, g_info)             ((stk_data)->gops->register_gpio_irq(g_info))
#define STK6DAX_GPIO_IRQ_START(stk_data, g_info)                ((stk_data)->gops->start_gpio_irq(g_info))
#define STK6DAX_GPIO_IRQ_STOP(stk_data, g_info)                 ((stk_data)->gops->stop_gpio_irq(g_info))
#define STK6DAX_GPIO_IRQ_REMOVE(stk_data, g_info)               ((stk_data)->gops->remove(g_info))

#define STK6DAX_ALS_REPORT(stk_data, als_data, num)         if ((stk_data)->als_report_cb)      ((stk_data)->als_report_cb(stk_data, als_data, num))

#define STK_ABS(x)              ((x < 0)? (-x):(x))

enum fft_size {
	FFT_128 = 128,
	FFT_256 = 256,
	FFT_512 = 512,
	FFT_1024 = 1024,
	//FFT_2048 = 2048,  // not ready
};

// sec_fft
#define SEC_FFT_SIZE FFT_1024
#define SAMPLING_TIME                   (488275)  /* nsec (2048Hz) */
#define FLICKER_AVG_SHIFT_CLEAR         15  //DG 1024 + FIFO AG 32
#define FLICKER_AVG_SHIFT_IR            14  //DG 1024 + FIFO AG 16
#define FLICKER_AVG_SHIFT_UV            14  //DG 1024 + FIFO AG 16
#define SEC_LOCAL_AVG_SIZE	            128  //  1024/n  recommended,  no 1024

// average/max thd
#define FLICKER_AVGMAX_THD      65LL
#define FLICKER_AVGMAX_THD2     29LL

// sec_ calc_thd
#define FLICKER_THD_CLEAR       1800LL    /* 1.8 * 1000 */
#define FLICKER_THD_RATIO       3LL       /* 0.003 * 1000 */
#define FLICKER_GAIN_MAX        256LL    /* 256 */
#define FLICKER_THD_RATIO_AUTO  1000LL    /* 1 * 1000 */

typedef struct stk6dax_data stk6dax_data;
typedef void (*STK_REPORT_CB)(stk6dax_data *, uint32_t*, uint32_t);

/* platform data */
struct stk6dax_platform_data
{
	uint32_t    als_scale;
	uint32_t    int_flags;
};
typedef enum
{
	STK6DAX_NONE        = 0x0,
	STK6DAX_ALS         = 0x1,
	STK6DAX_ALL         = 0x2,
} stk6dax_sensor_type;

typedef enum
{
	STK6DAX_DATA_TIMER_ALPS,
#ifdef STK_FIFO_ENABLE
	//STK6DAX_FIFO_RELEASE_TIMER,
#endif
} stk6dax_timer_type;

typedef struct stk6dax_register_table
{
	uint8_t address;
	uint8_t value;
	uint8_t mask_bit;
} stk6dax_register_table;

#ifdef STK_ALS_CALI
typedef enum
{
	STK6DAX_CALI_IDLE,
	STK6DAX_CALI_RUNNING,
	STK6DAX_CALI_FAILED,
	STK6DAX_CALI_DONE
} stk6dax_calibration_status;
#endif

#ifdef STK_ALS_HAGC
typedef enum
{
    STK6DAX_ALS_DGAIN_MULTI1     = 1,
    STK6DAX_ALS_DGAIN_MULTI4     = 4,
    STK6DAX_ALS_DGAIN_MULTI16    = 16,
    STK6DAX_ALS_DGAIN_MULTI64    = 64,
    STK6DAX_ALS_DGAIN_MULTI128   = 128,
    STK6DAX_ALS_DGAIN_MULTI256   = 256,
    STK6DAX_ALS_DGAIN_MULTI512   = 512,
    STK6DAX_ALS_DGAIN_MULTI1024  = 1024,
} stk6dax_als_dgain_multi;

typedef enum
{
    STK6DAX_ALS_AGAIN_MULTI1   = 1,
    STK6DAX_ALS_AGAIN_MULTI2   = 2,
    STK6DAX_ALS_AGAIN_MULTI4   = 4,
} stk6dax_als_again_multi;

typedef enum
{
    STK6DAX_ALS_FIFO_AGAIN_MULTI1   = 1,
    STK6DAX_ALS_FIFO_AGAIN_MULTI2   = 2,
    STK6DAX_ALS_FIFO_AGAIN_MULTI4   = 4,
    STK6DAX_ALS_FIFO_AGAIN_MULTI8   = 8,
    STK6DAX_ALS_FIFO_AGAIN_MULTI16  = 16,
    STK6DAX_ALS_FIFO_AGAIN_MULTI32  = 32,
} stk6dax_als_fifo_again_multi;
#endif

enum Sample_Rate {
    Sample_Rate_MIN = 0,
    Sample_Rate_2000 = Sample_Rate_MIN,
    Sample_Rate_2048,
    Sample_Rate_2098,
    Sample_Rate_MAX = Sample_Rate_2098,
};

typedef struct stk6dax_cali_table
{
	uint32_t als_version;
	uint32_t als_scale;
	uint32_t als_bias;
} stk6dax_cali_table;

typedef struct stk6dax_cali_info
{
#ifdef STK_ALS_CALI
	stk6dax_calibration_status  cali_status;
#endif
	stk6dax_cali_table          cali_para;
} stk6dax_cali_info;

typedef struct sample_rate_setting
{
	uint32_t                    als_it;
	uint32_t                    als_it_ext;
	uint32_t                    IC_delay;
	uint32_t                    buf_size;
	uint32_t                    sampling_time;
	uint32_t                    sample_rate;
} sample_rate_setting;

typedef struct stk6dax_als_info
{
	bool                        first_init;
	bool                        cali_enable;
	bool                        enable;
	uint32_t                    scale;
	uint32_t                    scale_d;
	bool                        is_data_ready;
	uint16_t                    als_it;
	uint8_t                     cali_failed_count;
	uint64_t                    last_raw_data[STK6DAX_TYPE_MAX];
	uint16_t                    als_cali_data;
	uint16_t                    last_lux;
#ifdef STK_ALS_HAGC
    uint16_t                    als_agc_sum;
    uint16_t                    als_cur_dgain[STK6DAX_TYPE_MAX];
    uint16_t                    als_cur_again[STK6DAX_TYPE_MAX];
    uint16_t                    als_cur_pd_reduce[STK6DAX_TYPE_MAX];
    uint8_t                     als_cur_pd_mode;
    uint32_t                    als_cur_ratio[STK6DAX_TYPE_MAX];
    uint8_t                     als_agc_sum_flag;
#endif
} stk6dax_als_info;

#ifdef STK_FIFO_ENABLE
typedef struct stk6dax_fifo_info
{
	bool                        fifo_enable;
	bool                        is_fifobuf_alloc;
    uint32_t                    fifo_data0[STK_FIFO_I2C_READ_FRAME_TARGET];
    uint32_t                    fifo_data1[STK_FIFO_I2C_READ_FRAME_TARGET];
    uint32_t                    fifo_data2[STK_FIFO_I2C_READ_FRAME_TARGET];
    uint32_t                    fifo_data3[STK_FIFO_I2C_READ_FRAME_TARGET];
    uint8_t                     raw_data[STK_FIFO_DATA_BUFFER_LEN];
#ifdef SEC_FFT_FLICKER_1024
	uint32_t                    fifo_data_clear[FFT_BUF_SIZE];
	uint32_t                    fifo_data_uv[FFT_BUF_SIZE];
    uint32_t                    fifo_data_uv_dummy[FFT_BUF_SIZE];
	uint32_t                    fifo_data_ir[FFT_BUF_SIZE];
	uint32_t                    fifo_gain_clear[FFT_BUF_SIZE];
	uint32_t                    fifo_gain_uv[FFT_BUF_SIZE];
	uint32_t                    fifo_gain_ir[FFT_BUF_SIZE];
	uint8_t                     fifo_xflag[FFT_BUF_SIZE];

#endif
    uint64_t                    fifo_sum_als0;
    uint64_t                    fifo_sum_als1;
    uint64_t                    fifo_sum_als2;
    uint64_t                    fifo_sum_als3;
	uint32_t                    fifo_sum_cnt;
	uint16_t                    target_frame_count;
	uint16_t                    read_frame;
	uint16_t                    read_max_data_byte;
	uint8_t                     latency_status;
	uint8_t                     data_type;
	bool                        sel_mode;
	uint8_t                     frame_byte;
	uint8_t                     frame_data;
	uint16_t                    last_frame_count;
	bool                        fifo_reading;
	bool                        ext_clk_chk;
	bool                        pre_ext_clk_chk;
	uint16_t                    block_size;
#ifdef STK_FFT_FLICKER
    uint32_t                    fft_buf[FFT_BUF_SIZE];
    uint32_t                    fft_buf_idx;
	uint32_t                    fft_uv_buf[FFT_BUF_SIZE];
	uint32_t                    fft_uv_dummy_buf[FFT_BUF_SIZE];
	uint32_t                    fft_ir_buf[FFT_BUF_SIZE];
	uint32_t                    fft_gain_clear[FFT_BUF_SIZE];
	uint32_t                    fft_gain_uv[FFT_BUF_SIZE];
	uint32_t                    fft_gain_ir[FFT_BUF_SIZE];
	uint8_t                     fft_xflag[FFT_BUF_SIZE];
#endif
} stk6dax_fifo_info;
#endif

#define PWR_ON		1
#define PWR_OFF		0
#define PM_RESUME	1
#define PM_SUSPEND	0

struct stk6dax_data
{
	struct stk6dax_platform_data *pdata;
	const struct stk_bus_ops        *bops;
	struct mutex            config_lock;
#if defined(CONFIG_AMS_ALS_COMPENSATION_FOR_AUTO_BRIGHTNESS)
	struct mutex            enable_lock;
#endif
	const struct stk_timer_ops      *tops;
	const struct stk_gpio_ops       *gops;
	int                     bus_idx;
	stk_gpio_info           gpio_info;
#ifdef STK_ALS_CALI
	stk_timer_info          cali_timer_info;
#endif
	stk6dax_cali_info       cali_info;
	stk6dax_als_info        als_info;
	stk_timer_info          alps_timer_info;
	bool                    saturation;
#ifdef STK_FIFO_ENABLE
	stk6dax_fifo_info       fifo_info;
	// fifo control timer
	stk_timer_info          fifo_release_timer_info;
	uint64_t                clear_local_average;
	uint64_t                uv_local_average;
    uint64_t                uv_dummy_local_average;
	uint64_t                ir_local_average;
	bool                    is_clear_local_sat;
	bool                    is_uv_local_sat;
	bool                    is_ir_local_sat;
	int                     index_last;
	bool                    is_first;
	bool                    is_local_avg_update;
	uint32_t				flicker;
	uint32_t				uv_gain;
	uint32_t				clear_gain;
	uint32_t				ir_gain;
#endif
	uint8_t                 rid;
	uint8_t                 xflag;
	STK_REPORT_CB           als_report_cb;
	bool                    first_init;
	bool pm_state;
	u8 regulator_state;
	struct regulator*       regulator_vdd_1p8;
	struct regulator*       regulator_vbus_1p8;
	bool                    vdd_1p8_enable;
	bool                    vbus_1p8_enable;
	struct pinctrl          *als_pinctrl;
	struct pinctrl_state    *pins_sleep;
	struct pinctrl_state    *pins_active;
#if IS_ENABLED(CONFIG_SENSORS_FLICKER_SELF_TEST)
	bool                    eol_enabled;
	bool                    recover_state;
#endif
	int                     isTrimmed;
#if defined(CONFIG_AMS_ALS_COMPENSATION_FOR_AUTO_BRIGHTNESS)
	volatile bool           als_flag;
	volatile bool           flicker_flag;
#endif
#if IS_ENABLED(CONFIG_FLICKER_ANTI_ALIASING)
	int cur_sample_rate;
#endif
	int         			ext_clk_gpio;
	struct clk				*pclk;
	struct rcg_clk			*camcc_mclk5_rcg_clk;
	struct regulator		*reg;
	bool 					reg_enable;
	bool					use_ext_clk;
} ;

extern int als_debug;
extern int als_info;

#define ALS_DBG
//#define ALS_INFO

#ifndef ALS_dbg
#if defined(ALS_DBG)
#define ALS_dbg(format, arg...)		\
			printk(KERN_DEBUG "ALS_dbg : %s: %d " format, __func__, __LINE__, ##arg)
#define ALS_err(format, arg...)		\
			printk(KERN_DEBUG "ALS_err : %s: %d " format, __func__, __LINE__, ##arg)
#else
#define ALS_dbg(format, arg...)		{if (als_debug)\
			printk(KERN_DEBUG "ALS_dbg : %s: %d " format, __func__, __LINE__, ##arg);\
			}
#define ALS_err(format, arg...)		{if (als_debug)\
			printk(KERN_DEBUG "ALS_err : %s: %d " format, __func__, __LINE__, ##arg);\
			}
#endif
#endif

#ifndef ALS_info
#if defined(ALS_INFO)
#define ALS_info(format, arg...)	\
			printk(KERN_INFO "ALS_info : %s: %d " format, __func__, __LINE__, ##arg);
#else
#define ALS_info(format, arg...)	{if (als_info)\
			printk(KERN_INFO "ALS_info : %s: %d " format, __func__, __LINE__, ##arg);\
			}
#endif
#endif

void stk6dax_get_reg_default_setting(uint8_t reg, uint16_t* value);
int32_t stk6dax_request_registry(struct stk6dax_data *alps_data);
int32_t stk6dax_update_registry(struct stk6dax_data *alps_data);
int32_t stk6dax_alps_set_config(stk6dax_data *alps_data, bool en);
int32_t stk6dax_init_all_setting(stk6dax_data *alps_data);
int32_t stk6dax_als_get_data(stk6dax_data *alps_data, bool is_skip);
void stk6dax_dump_reg(struct stk6dax_data *alps_data);
void stk6dax_force_stop(stk6dax_data *alps_data);

extern int sensors_create_symlink(struct kobject *target, const char *name);
extern void sensors_remove_symlink(struct kobject *target, const char *name);
extern int sensors_register(struct device **dev, void *drvdata,
		struct device_attribute *attributes[], char *name);
extern void sensors_unregister(struct device *dev,
		struct device_attribute *attributes[]);

int32_t stk6dax_enable_als(stk6dax_data *alps_data, bool en);

#ifdef STK_ALS_HAGC
	uint16_t stk6dax_cal_curDGain(uint8_t gain_val);
	uint8_t stk6dax_als_get_again_multiple(uint8_t gain);
	uint8_t stk6dax_als_get_pd_multiple(uint8_t gain, uint8_t pd_mode, uint8_t data_type);
	int32_t stk6dax_get_curGain(struct stk6dax_data *alps_data);
	void stk6dax_als_get_ratio(struct stk6dax_data *alps_data);
#ifdef SEC_FFT_FLICKER_1024
	uint8_t stk6dax_sec_dgain(uint8_t gain_val);
	uint8_t stk6dax_sec_again(uint8_t gain, uint8_t data_type);
#endif
#endif
#ifdef STK_FIFO_ENABLE
	void stk6dax_fifo_init(struct stk6dax_data *alps_data);
	int32_t stk6dax_enable_fifo(struct stk6dax_data *alps_data, bool en);
	void stk6dax_fifo_get_data(struct stk6dax_data *alps_data, uint16_t frame_num);
	void stk6dax_get_fifo_data_polling(struct stk6dax_data *alps_data);
#endif
#if defined(CONFIG_AMS_ALS_COMPENSATION_FOR_AUTO_BRIGHTNESS)
void stk_als_init(struct stk6dax_data *alps_data);
void stk_als_start(struct stk6dax_data *alps_data);
void stk_als_stop(struct stk6dax_data *alps_data);
#endif
int32_t stk_power_ctrl(struct stk6dax_data *alps_data, bool en);
void stk6dax_pin_control(struct stk6dax_data *alps_data, bool pin_set);
void stk_sec_report(struct stk6dax_data *alps_data);
#if IS_ENABLED(CONFIG_FLICKER_ANTI_ALIASING)
void stk6dax_switch_sample_rate(struct stk6dax_data *alps_data);
#endif
#endif // __STK6DAX_H__
