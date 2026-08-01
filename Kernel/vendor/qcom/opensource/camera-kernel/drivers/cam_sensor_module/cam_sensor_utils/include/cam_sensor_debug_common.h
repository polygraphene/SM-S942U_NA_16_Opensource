#ifndef _CAM_SENSOR_DEBUG_COMMON_H_
#define _CAM_SENSOR_DEBUG_COMMON_H_


struct cam_sensor_i2c_reg_array indirect_read_reg_array[] = {
	{0x602C, 0x0000, 0, 0},
	{0x602E, 0x0000, 0, 0},
};

struct cam_sensor_i2c_reg_array indirect_write_reg_array[] = {
	{0x6028, 0x0000, 0, 0},
	{0x602a, 0x0000, 0, 0},
};


#endif //_CAM_SENSOR_DEBUG_COMMON_H_
