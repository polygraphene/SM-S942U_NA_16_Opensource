#ifndef _LINUX_VLU_H
#define _LINUX_VLU_H

#include <linux/fs.h>

struct vlu_operations {
	int (*set_device)(struct file *control, char *vlu_path);
	int (*get_region_boundary)(struct file *control,
			unsigned int *boundary);
	int (*set_region_boundary)(struct file *control, unsigned int boundary);
	int (*enable_device)(struct file *control);
	int (*disable_device)(struct file *control);
	int (*get_region_length)(struct file *control, unsigned int *length);
	int (*expand_region_length)(struct file *control, unsigned int region,
			unsigned int length);
	int (*is_expandable)(struct file *control, unsigned long long limit);
};

#endif
