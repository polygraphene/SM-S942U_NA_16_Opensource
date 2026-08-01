// SPDX-License-Identifier: GPL-2.0-only
#include <linux/platform_device.h>
#include <linux/refcount.h>
#include <linux/device.h>
#include <linux/module.h>
#include <linux/mm.h>
#include <linux/cdev.h>
#include <linux/poll.h>
#include <linux/idr.h>
#include <linux/of.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/termios.h>
#include <linux/string.h>
#include <linux/gpio.h>
#include <linux/of_gpio.h>
#include <linux/gpio/consumer.h>
#include <linux/regulator/consumer.h>
#include <linux/delay.h>
#include <linux/irq.h>
#include <linux/interrupt.h>
#include <linux/soc/qcom/smem.h>
#include <linux/samsung/debug/qcom/sec_qc_smem.h>
#include <linux/pinctrl/consumer.h>

#include "sec_ipc_tiantong.h"

static struct class *tiantong_class;
static struct cdev tiantong_cdev;
static dev_t dev_num;
static struct tiantong_regulator tt_reg;
static struct tiantong_gpio tt_gpio;

struct pinctrl *pinctrl;
struct pinctrl_state *gpio_active;
struct pinctrl_state *gpio_shutdown;

static int is_satellite_supported;
static bool tiantong_ldo_dio8018;
static bool cp_active;

static const struct of_device_id tiantong_control_match_table[] = {
	{ .compatible = "sylin,tiantong-control"},
	{},
};

static const struct file_operations fops = {
	.owner = THIS_MODULE,
	.open = tiantong_open,
	.release = tiantong_close,
	.unlocked_ioctl = tiantong_ioctl,
};

#define LOG_TAG	"mif: "
#define mif_err(fmt, ...) \
	pr_err(LOG_TAG "%s: " pr_fmt(fmt), __func__, ##__VA_ARGS__)
#define mif_info(fmt, ...) \
	pr_info(LOG_TAG "%s: " pr_fmt(fmt), __func__, ##__VA_ARGS__)

static inline void tiantong_print_pin_status(void)
{
	if (tiantong_ldo_dio8018)
		mif_info("b:%d r:%d io:%d avdd_rx:%d avdd_tx:%d f:%d 0p8:%d 2p8:%d\n",
			gpio_get_value(tt_gpio.bootmode1),
			gpio_get_value(tt_gpio.reset),
			regulator_is_enabled(tt_reg.vrf_tiantong_io_1p8),
			regulator_is_enabled(tt_reg.vrf_tiantong_avdd_rx_1p8),
			regulator_is_enabled(tt_reg.vrf_tiantong_avdd_tx_1p8),
			regulator_is_enabled(tt_reg.vcc_flash_1v8),
			regulator_is_enabled(tt_reg.vrf_tiantong_0p8),
			regulator_is_enabled(tt_reg.vdd_nla_tiantong_2p8));
	else
		mif_info("bootmode1: %d, reset: %d, vrf_1p8: %d, vrf_1p8_2: %d, vrf_0p8: %d\n",
			gpio_get_value(tt_gpio.bootmode1),
			gpio_get_value(tt_gpio.reset),
			gpio_get_value(tt_gpio.vrf_1p8),
			gpio_get_value(tt_gpio.vrf_1p8_2),
			gpio_get_value(tt_gpio.vrf_0p8));
}

static int tiantong_set_regulator_disable(struct regulator *reg)
{
	int ret = 0;

	ret = regulator_is_enabled(reg);
	if (ret < 0) {
		mif_err("regulator_is_enabled error:%d\n", ret);
		return ret;
	}

	if (ret) {
		ret = regulator_disable(reg);
		if (ret < 0) {
			mif_err("regulator_disable error:%d\n", ret);
			return ret;
		}
	}
	return ret;
}

static int tiantong_set_regulator_enable(struct regulator *reg)
{
	int ret = 0;

	ret = regulator_is_enabled(reg);
	if (ret < 0) {
		mif_err("regulator_is_enabled error:%d\n", ret);
		return ret;
	}

	if (ret != 1) {
		ret = regulator_enable(reg);
		if (ret < 0) {
			mif_err("regulator_enable error:%d\n", ret);
			return ret;
		}
	}

	return ret;
}

static int tiantong_enable_ext_32k_clk(int enable)
{
	int ret = 0;

	mif_info("+++, %d\n", enable);
	if (enable) {
		ret = pinctrl_select_state(pinctrl, gpio_active);
		if (ret) {
			mif_err("failed to set pinctrl active state %d\n", ret);
			return ret;
		}
	} else {
		ret = pinctrl_select_state(pinctrl, gpio_shutdown);
		if (ret) {
			mif_err("failed to set pinctrl shutdown state %d\n", ret);
			return ret;
		}
	}

	return ret;
}

static int tiantong_set_power_32k(int val)
{
	int ret;

	tiantong_enable_ext_32k_clk(val);

	if (!tiantong_ldo_dio8018) {
		gpio_set_value(tt_gpio.vrf_1p8, val);
		gpio_set_value(tt_gpio.vrf_1p8_2, val);

		return 0;
	}

	if (val) {
		ret = tiantong_set_regulator_enable(tt_reg.vrf_tiantong_io_1p8);
		if (ret < 0)
			mif_err("regulator enable for vrf_tiantong_io_1p8 error:%d\n", ret);

		ret = tiantong_set_regulator_enable(tt_reg.vrf_tiantong_avdd_rx_1p8);
		if (ret < 0)
			mif_err("regulator enable for vrf_tiantong_avdd_rx_1p8 error:%d\n", ret);

		ret = tiantong_set_regulator_enable(tt_reg.vrf_tiantong_avdd_tx_1p8);
		if (ret < 0)
			mif_err("regulator enable for vrf_tiantong_avdd_tx_1p8 error:%d\n", ret);

		ret = tiantong_set_regulator_enable(tt_reg.vcc_flash_1v8);
		if (ret < 0)
			mif_err("regulator enable for vcc_flash_1v8 error:%d\n", ret);
	} else {
		ret = tiantong_set_regulator_disable(tt_reg.vrf_tiantong_io_1p8);
		if (ret < 0)
			mif_err("regulator disable for vrf_tiantong_io_1p8 error:%d\n", ret);

		ret = tiantong_set_regulator_disable(tt_reg.vrf_tiantong_avdd_rx_1p8);
		if (ret < 0)
			mif_err("regulator disable for vrf_tiantong_avdd_rx_1p8 error:%d\n", ret);

		ret = tiantong_set_regulator_disable(tt_reg.vrf_tiantong_avdd_tx_1p8);
		if (ret < 0)
			mif_err("regulator disable for vrf_tiantong_avdd_tx_1p8 error:%d\n", ret);

		ret = tiantong_set_regulator_disable(tt_reg.vcc_flash_1v8);
		if (ret < 0)
			mif_err("regulator disable for vcc_flash_1v8 error:%d\n", ret);
	}

	return 0;
}

static int tiantong_set_power_19p2m(int val)
{
	int ret;

	if (!tiantong_ldo_dio8018) {
		gpio_set_value(tt_gpio.vrf_0p8, val);
		return 0;
	}

	if (val) {
		ret = tiantong_set_regulator_enable(tt_reg.vrf_tiantong_0p8);
		if (ret < 0)
			mif_err("regulator enable for vrf_tiantong_0p8 error:%d\n", ret);

		ret = tiantong_set_regulator_enable(tt_reg.vdd_nla_tiantong_2p8);
		if (ret < 0)
			mif_err("regulator enable for vdd_nla_tiantong_2p8 error:%d\n", ret);
	} else {
		ret = tiantong_set_regulator_disable(tt_reg.vrf_tiantong_0p8);
		if (ret < 0)
			mif_err("regulator disable for vrf_tiantong_0p8 error:%d\n", ret);

		ret = tiantong_set_regulator_disable(tt_reg.vdd_nla_tiantong_2p8);
		if (ret < 0)
			mif_err("regulator disable for vdd_nla_tiantong_2p8 error:%d\n", ret);
	}

	return 0;
}

static int tiantong_init_cdev(void)
{
	struct device *dev_struct;
	int ret = 0;

	mif_info("++\n");

	ret = alloc_chrdev_region(&dev_num, MINOR_BASE, MINOR_NUM, DEVICE_NAME);
	if (ret < 0) {
		mif_err("failed to allocate device num for %s, error:%d\n", DEVICE_NAME, ret);
		return ret;
	}

	cdev_init(&tiantong_cdev, &fops);

	ret = cdev_add(&tiantong_cdev, dev_num, MINOR_NUM);
	if (ret < 0) {
		mif_err("failed to add a cdev struct. error:%d\n", ret);
		goto unreg_device_num;
	}

	tiantong_class = class_create(DEVICE_NAME);
	if (IS_ERR(tiantong_class)) {
		mif_err("failed to create a class struct\n");
		ret = -1;
		goto unreg_cdev;
	}

	dev_struct = device_create(tiantong_class, NULL, dev_num, NULL, DEVICE_NAME);
	if (IS_ERR(dev_struct)) {
		mif_err("failed to create a device file\n");
		ret = -2;
		goto unreg_class;
	}

	mif_info("Major: %d, Minor:%d\n", MAJOR(dev_num), MINOR(dev_num));
	return 0;

unreg_class:
	class_destroy(tiantong_class);

unreg_cdev:
	cdev_del(&tiantong_cdev);

unreg_device_num:
	unregister_chrdev_region(MKDEV(dev_num, MINOR_BASE), MINOR_NUM);

	mif_info("init cdev failed --\n");
	return ret;
}

void tiantong_set_ap2cp_wakeup(int value)
{
	gpio_set_value(tt_gpio.ap2cp_wakeup, value);
}
EXPORT_SYMBOL(tiantong_set_ap2cp_wakeup);

int tiantong_get_ap2cp_wakeup(void)
{
	return gpio_get_value(tt_gpio.ap2cp_wakeup);
}
EXPORT_SYMBOL(tiantong_get_ap2cp_wakeup);

int tiantong_get_ap2cp_status(void)
{
	return gpio_get_value(tt_gpio.ap2cp_status);
}
EXPORT_SYMBOL(tiantong_get_ap2cp_status);

int tiantong_get_cp2ap_wakeup(void)
{
	return gpio_get_value(tt_gpio.cp2ap_wakeup);
}
EXPORT_SYMBOL(tiantong_get_cp2ap_wakeup);

int tiantong_get_cp2ap_status(void)
{
	return gpio_get_value(tt_gpio.cp2ap_status);
}
EXPORT_SYMBOL(tiantong_get_cp2ap_status);

int tiantong_active(void)
{
	return cp_active;
}
EXPORT_SYMBOL(tiantong_active);

static int tiantong_init_dio8018(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;

	mif_info("init dio8018 regulator\n");

	tt_reg.vrf_tiantong_io_1p8 = devm_regulator_get(dev, "vrf_tiantong_io_1p8");
	if (IS_ERR(tt_reg.vrf_tiantong_io_1p8)) {
		mif_err("get vrf_tiantong_io_1p8 failed\n");
		return -EINVAL;
	}

	tt_reg.vrf_tiantong_avdd_rx_1p8 = devm_regulator_get(dev, "vrf_tiantong_avdd_rx_1p8");
	if (IS_ERR(tt_reg.vrf_tiantong_avdd_rx_1p8)) {
		mif_err("get vrf_tiantong_avdd_rx_1p8 failed\n");
		return -EINVAL;
	}

	tt_reg.vrf_tiantong_avdd_tx_1p8 = devm_regulator_get(dev, "vrf_tiantong_avdd_tx_1p8");
	if (IS_ERR(tt_reg.vrf_tiantong_avdd_tx_1p8)) {
		mif_err("get vrf_tiantong_avdd_tx_1p8 failed\n");
		return -EINVAL;
	}

	tt_reg.vrf_tiantong_0p8 = devm_regulator_get(dev, "vrf_tiantong_0p8");
	if (IS_ERR(tt_reg.vrf_tiantong_0p8)) {
		mif_err("get vrf_tiantong_0p8 failed\n");
		return -EINVAL;
	}

	tt_reg.vcc_flash_1v8 = devm_regulator_get(dev, "vcc_flash_1v8");
	if (IS_ERR(tt_reg.vcc_flash_1v8)) {
		mif_err("get vcc_flash_1v8 failed\n");
		return -EINVAL;
	}

	tt_reg.vdd_nla_tiantong_2p8 = devm_regulator_get(dev, "vdd_nla_tiantong_2p8");
	if (IS_ERR(tt_reg.vdd_nla_tiantong_2p8)) {
		mif_err("get vdd_nla_tiantong_2p8 failed\n");
		return -EINVAL;
	}

	return 0;
}

static int tiantong_init_gpio(struct platform_device *pdev)
{
	struct device_node *np;
	int ret = 0;

	mif_info("++\n");
	np = pdev->dev.of_node;

	tt_gpio.bootmode1 = of_get_named_gpio(np, "sylin,bootmode-gpio", 0);
	if (!gpio_is_valid(tt_gpio.bootmode1)) {
		mif_err("bootmode-gpio is not valid: %d\n", tt_gpio.bootmode1);
		return -EINVAL;
	}

	tt_gpio.reset = of_get_named_gpio(np, "sylin,reset-gpio", 0);
	if (!gpio_is_valid(tt_gpio.reset)) {
		mif_err("reset_gpio is not valid: %d\n", tt_gpio.reset);
		return -EINVAL;
	}

	tt_gpio.ap2cp_wakeup = of_get_named_gpio(np, "sylin,ap2cp-wakeup-gpio", 0);
	if (!gpio_is_valid(tt_gpio.ap2cp_wakeup)) {
		mif_err("ap2cp_wakeup_gpio is not valid: %d\n", tt_gpio.ap2cp_wakeup);
		return -EINVAL;
	}

	tt_gpio.cp2ap_wakeup = of_get_named_gpio(np, "sylin,cp2ap-wakeup-gpio", 0);
	if (!gpio_is_valid(tt_gpio.cp2ap_wakeup)) {
		mif_err("cp2ap_wakeup_gpio is not valid: %d\n", tt_gpio.cp2ap_wakeup);
		return -EINVAL;
	}
	tt_gpio.irq_cp2ap_wakeup = gpio_to_irq(tt_gpio.cp2ap_wakeup);

	tt_gpio.ap2cp_status = of_get_named_gpio(np, "sylin,ap2cp-status-gpio", 0);
	if (!gpio_is_valid(tt_gpio.ap2cp_status)) {
		mif_err("ap2cp_status_gpio is not valid: %d\n", tt_gpio.ap2cp_status);
		return -EINVAL;
	}

	tt_gpio.cp2ap_status = of_get_named_gpio(np, "sylin,cp2ap-status-gpio", 0);
	if (!gpio_is_valid(tt_gpio.cp2ap_status)) {
		mif_err("cp2ap_status_gpio is not valid: %d\n", tt_gpio.cp2ap_status);
		return -EINVAL;
	}
	tt_gpio.irq_cp2ap_status = gpio_to_irq(tt_gpio.cp2ap_status);

	tt_gpio.sleep_clk = of_get_named_gpio(np, "sylin,sleep-clk-gpio", 0);
	if (!gpio_is_valid(tt_gpio.sleep_clk)) {
		mif_err("sleep-clk-gpio is not valid: %d\n", tt_gpio.sleep_clk);
		return -EINVAL;
	}

	/* pinctrl for pmk8850 gpio: 32k sleep_clk */
	pinctrl = devm_pinctrl_get(&pdev->dev);
	if (IS_ERR_OR_NULL(pinctrl)) {
		mif_err("No pinctrl config specified!\n");
		return PTR_ERR(pinctrl);
	}

	gpio_active = pinctrl_lookup_state(pinctrl, "active");
	if (IS_ERR_OR_NULL(gpio_active)) {
		mif_err("No active config specified!\n");
		return PTR_ERR(gpio_active);
	}

	gpio_shutdown = pinctrl_lookup_state(pinctrl, "shutdown");
	if (IS_ERR_OR_NULL(gpio_shutdown)) {
		mif_err("No shutdown config specified!\n");
		return PTR_ERR(gpio_shutdown);
	}

	if (tiantong_ldo_dio8018) {
		ret = tiantong_init_dio8018(pdev);
		if (ret != 0) {
			mif_err("init dio8018 regulator failed\n");
			return -EINVAL;
		}
	} else {
		tt_gpio.vrf_1p8 = of_get_named_gpio(np, "sylin,vrf-tiantong-1p8", 0);
		if (!gpio_is_valid(tt_gpio.vrf_1p8)) {
			mif_err("vrf-tiantong-1p8 is not valid: %d\n", tt_gpio.vrf_1p8);
			return -EINVAL;
		}

		tt_gpio.vrf_1p8_2 = of_get_named_gpio(np, "sylin,vrf-tiantong-1p8-2", 0);
		if (!gpio_is_valid(tt_gpio.vrf_1p8_2)) {
			mif_err("sylin,vrf-tiantong-1p8-2 is not valid: %d\n", tt_gpio.vrf_1p8_2);
			return -EINVAL;
		}

		tt_gpio.vrf_0p8 = of_get_named_gpio(np, "sylin,vrf-tiantong-0p8", 0);
		if (!gpio_is_valid(tt_gpio.vrf_0p8)) {
			mif_err("vrf-tiantong-0p8 is not valid: %d\n", tt_gpio.vrf_0p8);
			return -EINVAL;
		}
	}

	ret = gpio_request_one(tt_gpio.bootmode1, GPIOF_OUT_INIT_LOW, "tiantong_bootmode1");
	if (ret < 0) {
		mif_err("request bootmode failed:%d gpio:%d\n", ret, tt_gpio.bootmode1);
		return ret;
	}

	ret = gpio_request_one(tt_gpio.reset, GPIOF_OUT_INIT_LOW, "tiantong_reset");
	if (ret < 0) {
		mif_err("request reset failed:%d gpio:%d\n", ret, tt_gpio.reset);
		return ret;
	}

	ret = gpio_request_one(tt_gpio.ap2cp_wakeup, GPIOF_OUT_INIT_LOW, "tiantong_ap2cp_wakeup");
	if (ret < 0) {
		mif_err("request ap2cp_wakeup failed:%d gpio:%d\n", ret, tt_gpio.ap2cp_wakeup);
		return ret;
	}

	ret = gpio_request_one(tt_gpio.cp2ap_wakeup, GPIOF_IN, "tiantong_cp2ap_wakeup");
	if (ret < 0) {
		mif_err("request cp2ap_wakeup failed:%d gpio:%d\n", ret, tt_gpio.cp2ap_wakeup);
		return ret;
	}
	ret = gpio_request_one(tt_gpio.ap2cp_status, GPIOF_OUT_INIT_LOW, "tiantong_ap2cp_status");
	if (ret < 0) {
		mif_err("request ap2cp_status failed:%d gpio:%d\n", ret, tt_gpio.ap2cp_status);
		return ret;
	}

	ret = gpio_request_one(tt_gpio.cp2ap_status, GPIOF_IN, "tiantong_cp2ap_status");
	if (ret < 0) {
		mif_err("request cp2ap_status failed:%d gpio:%d\n", ret, tt_gpio.cp2ap_status);
		return ret;
	}

	ret = gpio_request_one(tt_gpio.sleep_clk, GPIOF_OUT_INIT_LOW, "tiantong_sleep_clk");
	if (ret < 0) {
		mif_err("request sleep_clk failed:%d gpio:%d\n", ret, tt_gpio.sleep_clk);
		return ret;
	}

	if (!tiantong_ldo_dio8018) {
		ret = gpio_request_one(tt_gpio.vrf_1p8, GPIOF_OUT_INIT_LOW, "tiantong_vrf_1p8");
		if (ret < 0) {
			mif_err("request vrf_1p8 failed:%d gpio:%d\n", ret, tt_gpio.vrf_1p8);
			return ret;
		}

		ret = gpio_request_one(tt_gpio.vrf_1p8_2, GPIOF_OUT_INIT_LOW, "tiantong_vrf_1p8_2");
		if (ret < 0) {
			mif_err("request vrf_1p8_2 failed:%d gpio:%d\n", ret, tt_gpio.vrf_1p8_2);
			return ret;
		}

		ret = gpio_request_one(tt_gpio.vrf_0p8, GPIOF_OUT_INIT_LOW, "tiantong_vrf_0p8");
		if (ret < 0) {
			mif_err("request vrf_0p8 failed:%d gpio:%d\n", ret, tt_gpio.vrf_0p8);
			return ret;
		}
	}

	mif_info("--\n");
	return 0;
}

static int tiantong_power_on(void)
{
	mif_info("++ power on tiantong modem\n");

	tiantong_print_pin_status();

	tiantong_set_power_32k(1);
	gpio_set_value(tt_gpio.bootmode1, 1);

	mdelay(2);
	tiantong_set_power_19p2m(1);

	mdelay(1);
	gpio_set_value(tt_gpio.reset, 0);
	mdelay(2);
	gpio_set_value(tt_gpio.reset, 1);

	mdelay(1);
	tiantong_print_pin_status();

	gpio_set_value(tt_gpio.ap2cp_status, 1);

	mif_info("-- power on tiantong modem done\n");
	return 0;
}

static int tiantong_power_off(void)
{
	mif_info("++ power off tiantong modem\n");

	cp_active = false;

	tiantong_print_pin_status();

	gpio_set_value(tt_gpio.reset, 0);
	mdelay(2);

	tiantong_set_power_19p2m(0);
	mdelay(2);

	tiantong_set_power_32k(0);
	gpio_set_value(tt_gpio.bootmode1, 0);

	mdelay(1);
	tiantong_print_pin_status();

	gpio_set_value(tt_gpio.ap2cp_status, 0);

	mif_info("-- power off tiantong modem done\n");
	return 0;
}

static int tiantong_reset(void)
{
	mif_info("++ reset tiantong modem\n");

	cp_active = false;

	tiantong_print_pin_status();

	gpio_set_value(tt_gpio.reset, 0);
	mdelay(1);
	gpio_set_value(tt_gpio.reset, 1);

	mdelay(1);
	tiantong_print_pin_status();

	gpio_set_value(tt_gpio.ap2cp_status, 1);

	mif_info("-- reset tiantong modem done\n");
	return 0;
}

static long tiantong_ioctl(struct file *file, unsigned int cmd, unsigned long arg)
{
	int val = 0;
	int ret;

	switch (cmd) {
	case TT_BOOT_MODE:
		ret = copy_from_user(&val, (void __user *)arg, sizeof(int));
		if (ret != 0) {
			mif_err("cmd:TT_BOOT_MODE ret:%d\n", ret);
			return -EFAULT;
		}
		mif_info("cmd TT_BOOT_MODE, val:%d\n", val);
		gpio_set_value(tt_gpio.bootmode1, val);
		break;
	case TT_RESET_N:
		ret = copy_from_user(&val, (void __user *)arg, sizeof(int));
		if (ret != 0) {
			mif_err("cmd: TT_RESET_N ret:%d\n", ret);
			return -EFAULT;
		}
		mif_info("cmd TT_RESET_N, val:%d\n", val);
		gpio_set_value(tt_gpio.reset, val);
		break;
	case TT_AP2CP_WAKE:
		ret = copy_from_user(&val, (void __user *)arg, sizeof(int));
		if (ret != 0) {
			mif_err("cmd:TT_AP2CP_WAKE ret:%d\n", ret);
			return -EFAULT;
		}
		mif_info("cmd TT_AP2CP_WAKE, val:%d\n", val);
		gpio_set_value(tt_gpio.ap2cp_wakeup, val);
		break;
	case TT_POWER_32K:
		ret = copy_from_user(&val, (void __user *)arg, sizeof(int));
		if (ret != 0) {
			mif_err("cmd:TT_POWER_32K ret:%d\n", ret);
			return -EFAULT;
		}
		mif_info("cmd TT_POWER_32K, val:%d\n", val);
		tiantong_set_power_32k(val);

		mdelay(1);
		tiantong_print_pin_status();
		break;
	case TT_POWER_19P2M:
		ret = copy_from_user(&val, (void __user *)arg, sizeof(int));
		if (ret != 0) {
			mif_err("cmd:TT_POWER_19P2M ret:%d\n", ret);
			return -EFAULT;
		}
		mif_info("cmd TT_POWER_19P2M, val:%d\n", val);
		tiantong_set_power_19p2m(val);

		mdelay(1);
		tiantong_print_pin_status();
		break;
	case IOCTL_CHECK_REGION:
		val = is_satellite_supported;
		mif_info("cmd IOCTL_CHECK_REGION :%d\n", val);
		if (copy_to_user((int __user *)arg, &val, sizeof(int)))
			return -EFAULT;
		break;
	case IOCTL_POWER_ON:
		mif_info("cmd IOCTL_POWER_ON\n");
		tiantong_power_on();
		break;
	case IOCTL_POWER_OFF:
		mif_info("cmd IOCTL_POWER_OFF\n");
		tiantong_power_off();
		break;
	case IOCTL_POWER_RESET:
		mif_info("cmd IOCTL_POWER_RESET\n");
		tiantong_reset();
		break;
	default:
		mif_info("UNKNOWN CMD:%d\n", cmd);
		return -EFAULT;
	}

	return 0;
}

static irqreturn_t tiantong_wakeup_irq(int isr, void *dev)
{
	struct tian_device *tian_dev = platform_get_drvdata(dev);

	mif_info("cmd cp2ap_wakeup, val:%d\n", tiantong_get_cp2ap_wakeup());
	if (tiantong_get_cp2ap_wakeup()) {
		__pm_relax(tian_dev->tian_wake);
		__pm_stay_awake(tian_dev->tian_wake);
	} else {
		__pm_relax(tian_dev->tian_wake);
	}

	return IRQ_HANDLED;
}

static irqreturn_t tiantong_status_irq(int isr, void *dev)
{
	mif_info("cmd cp2ap_status, val:%d\n", tiantong_get_cp2ap_status());

	if (tiantong_get_cp2ap_status())
		cp_active = true;

	return IRQ_HANDLED;
}

static int tiantong_irq_init(struct platform_device *pdev)
{
	dev_info(&pdev->dev, "%s ++\n", __func__);

	int ret = devm_request_irq(&pdev->dev, tt_gpio.irq_cp2ap_wakeup, tiantong_wakeup_irq,
			IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING | IRQF_ONESHOT,
			"tiantong_wakeup", pdev);
	if (ret) {
		mif_info("failed, %d\n", ret);
		return ret;
	}
	ret = irq_set_irq_wake(tt_gpio.irq_cp2ap_wakeup, 1);
	if (unlikely(ret))
		mif_info("failed to set IRQ wake:%d\n", ret);

	ret = devm_request_irq(&pdev->dev, tt_gpio.irq_cp2ap_status, tiantong_status_irq,
			IRQF_TRIGGER_RISING | IRQF_TRIGGER_FALLING | IRQF_ONESHOT,
			"tiantong_status", pdev);
	if (ret) {
		mif_info("failed, %d\n", ret);
		return ret;
	}

	dev_info(&pdev->dev, "%s --\n", __func__);

	return 0;
}

static int tiantong_open(struct inode *inode, struct file *file)
{
	mif_info("open /dev/%s\n", DEVICE_NAME);
	return 0;
}

static int tiantong_close(struct inode *inode, struct file *file)
{
	mif_info("close /dev/%s\n", DEVICE_NAME);
	return 0;
}

static int tiantong_get_region_id_from_smem(void)
{
	uint8_t *smem_region;
	size_t sz_alloc = sizeof(sec_smem_id_vendor1_share_t) + sizeof(sec_smem_header_t);
	sec_smem_id_vendor1_share_t *smem_vendor1;
	int region_id = -1;

	smem_region = qcom_smem_get(QCOM_SMEM_HOST_ANY, SMEM_ID_VENDOR1, &sz_alloc);
	if (!smem_region) {
		mif_err("get smem_id_vendor1 failed\n");
		return -ENOENT;
	}

	smem_vendor1 = (sec_smem_id_vendor1_share_t *)(smem_region + sizeof(sec_smem_header_t));

	region_id = smem_vendor1->hw_rev[2];
	mif_info("region_id:%d\n", region_id);

	return region_id;
}

static int tiantong_check_satellite_support(struct platform_device *pdev)
{
	int target_id, value;
	int is_supported = false, ret;

	value = tiantong_get_region_id_from_smem();
	ret = of_property_read_s32(pdev->dev.of_node, "sylin,target-id", &target_id);
	if (!ret && (value == target_id))
		is_supported = true;

	mif_info("-- value:%d target_id:%d is_supported:%d\n", value, target_id, is_supported);
	return is_supported;
}

static int tiantong_control_probe(struct platform_device *pdev)
{
	struct tian_device *tian_dev = NULL;
	int ret = 0;

	mif_info("++\n");

	is_satellite_supported = tiantong_check_satellite_support(pdev);
	if (!is_satellite_supported) {
		mif_err("This project doesn't support satellite modem\n");
		return -EINVAL;
	}

	tian_dev = kzalloc(sizeof(struct tian_device), GFP_KERNEL);
	if (!tian_dev)
		return -ENOMEM;

	tian_dev->pdev = pdev;
	platform_set_drvdata(pdev, tian_dev);

	tian_dev->tian_wake = wakeup_source_register(&pdev->dev,
			dev_name(&pdev->dev));
	if (!tian_dev->tian_wake) {
		dev_err(&pdev->dev,
				"Failed to register wakeup_source\n");
		return -ENOMEM;
	}

	cp_active = false;

	tiantong_ldo_dio8018 = of_property_read_bool(pdev->dev.of_node, "tiantong_ldo_dio8018");
	pr_info("%s: tiantong_ldo_dio8018:%d\n", __func__, tiantong_ldo_dio8018);

	ret = tiantong_init_gpio(pdev);
	if (ret < 0)
		mif_err("init tiantong gpio error:%d\n", ret);

	ret = tiantong_init_cdev();
	if (ret < 0)
		mif_err("init tiantong cdev error:%d\n", ret);

	ret = tiantong_irq_init(pdev);
	if (ret < 0)
		mif_err("init tiantong irq error:%d\n", ret);

	mif_info("--\n");
	return 0;
}

static void tiantong_control_remove(struct platform_device *pdev)
{
	struct tian_device *tian_dev = platform_get_drvdata(pdev);

	dev_t dev = MKDEV(dev_num, MINOR_BASE);

	mif_info("++\n");

	gpio_free(tt_gpio.bootmode1);
	gpio_free(tt_gpio.reset);
	gpio_free(tt_gpio.ap2cp_wakeup);
	gpio_free(tt_gpio.cp2ap_wakeup);
	gpio_free(tt_gpio.ap2cp_status);
	gpio_free(tt_gpio.cp2ap_status);
	gpio_free(tt_gpio.sleep_clk);
	if (!tiantong_ldo_dio8018) {
		gpio_free(tt_gpio.vrf_1p8);
		gpio_free(tt_gpio.vrf_1p8_2);
		gpio_free(tt_gpio.vrf_0p8);
	}

	device_destroy(tiantong_class, dev_num);
	class_destroy(tiantong_class);
	cdev_del(&tiantong_cdev);
	unregister_chrdev_region(dev, MINOR_NUM);

	platform_set_drvdata(pdev, NULL);

	wakeup_source_unregister(tian_dev->tian_wake);
	tian_dev->tian_wake = NULL;

	mif_info("--\n");
}

static int tiantong_suspend(struct device *dev)
{
	if (cp_active) {
		mif_info("ap2cp_wakeup: %d, cp2ap_wakeup:%d, ap2cp_status: %d, cp2ap_status: %d\n",
			gpio_get_value(tt_gpio.ap2cp_wakeup), gpio_get_value(tt_gpio.cp2ap_wakeup),
			gpio_get_value(tt_gpio.ap2cp_status), gpio_get_value(tt_gpio.cp2ap_status));
		gpio_set_value(tt_gpio.ap2cp_status, 0);
		usleep_range(10000, 20000);
		mif_info("ap2cp_wakeup: %d, cp2ap_wakeup:%d, ap2cp_status: %d, cp2ap_status: %d\n",
			gpio_get_value(tt_gpio.ap2cp_wakeup), gpio_get_value(tt_gpio.cp2ap_wakeup),
			gpio_get_value(tt_gpio.ap2cp_status), gpio_get_value(tt_gpio.cp2ap_status));
	}

	return 0;
}

static int tiantong_resume(struct device *dev)
{
	if (cp_active) {
		gpio_set_value(tt_gpio.ap2cp_status, 1);
		mif_info("ap2cp_wakeup: %d, cp2ap_wakeup:%d, ap2cp_status: %d, cp2ap_status: %d\n",
			gpio_get_value(tt_gpio.ap2cp_wakeup), gpio_get_value(tt_gpio.cp2ap_wakeup),
			gpio_get_value(tt_gpio.ap2cp_status), gpio_get_value(tt_gpio.cp2ap_status));
	}
	return 0;
}

static const struct dev_pm_ops tiantong_pm_ops = {
	SET_NOIRQ_SYSTEM_SLEEP_PM_OPS(tiantong_suspend, tiantong_resume)
};

static struct platform_driver tiantong_control_driver = {
	.probe = tiantong_control_probe,
	.remove = tiantong_control_remove,
	.driver = {
		.name = "sec_ipc_tiantong",
		.of_match_table = tiantong_control_match_table,
		.pm		= &tiantong_pm_ops,
	 },
};

static int __init tiantong_control_init(void)
{
	int ret;

	mif_info("++\n");

	ret = platform_driver_register(&tiantong_control_driver);
	if (ret) {
		mif_err("platform register failed %d\n", ret);
		return ret;
	}

	mif_info("--\n");
	return 0;
}

static void __exit tiantong_control_exit(void)
{
	platform_driver_unregister(&tiantong_control_driver);
}

module_init(tiantong_control_init);
module_exit(tiantong_control_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("SAMSUNG Electronics");
MODULE_DESCRIPTION("Tiantong Control Driver");
