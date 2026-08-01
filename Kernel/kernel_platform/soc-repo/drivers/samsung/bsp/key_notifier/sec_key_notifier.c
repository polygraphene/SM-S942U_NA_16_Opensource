// SPDX-License-Identifier: GPL-2.0
/*
 * COPYRIGHT(C) 2016-2025 Samsung Electronics Co., Ltd. All Right Reserved.
 */

#define pr_fmt(fmt) KBUILD_MODNAME ":%s() " fmt, __func__

#include <linux/module.h>
#include <linux/input.h>
#include <linux/notifier.h>
#include <linux/slab.h>

#include <linux/samsung/bsp/sec_key_notifier.h>
#include <linux/samsung/debug/sec_debug.h>

struct sec_kn_mdldata {
	spinlock_t lock;
	struct raw_notifier_head list;
	int used_event[KEY_MAX];
	struct input_handler handler;
};

static struct sec_kn_mdldata *sec_kn;

static inline void __update_used_event(struct sec_kn_mdldata *mdldata,
				       unsigned int event, bool increase)
{
	if (unlikely(event >= KEY_MAX)) {
		pr_warn("event (%d) must be less thant KEY_MAX!\n", event);
		pr_warn("Caller is %pS\n", __builtin_return_address(0));
		return;
	}

	if (increase)
		mdldata->used_event[event]++;
	else
		mdldata->used_event[event]--;

	if (unlikely(sec_debug_get_force_upload()))
		BUG_ON(mdldata->used_event[event] < 0);
}

static inline void __increase_used_event(struct sec_kn_mdldata *mdldata,
					 unsigned int event)
{
	__update_used_event(mdldata, event, true);
}

static inline int __register_notifier(struct sec_kn_mdldata *mdldata,
				      struct notifier_block *nb,
				      const unsigned int *events,
				      const size_t nr_events)
{
	unsigned long flags;
	size_t i;
	int err;

	spin_lock_irqsave(&mdldata->lock, flags);

	for (i = 0; i < nr_events; i++)
		__increase_used_event(mdldata, events[i]);

	err = raw_notifier_chain_register(&mdldata->list, nb);

	spin_unlock_irqrestore(&mdldata->lock, flags);

	return err;
}

int sec_kn_register_notifier(struct notifier_block *nb,
			     const unsigned int *events, const size_t nr_events)
{
	struct sec_kn_mdldata *mdldata = sec_kn;

	return __register_notifier(mdldata, nb, events, nr_events);
}
EXPORT_SYMBOL_GPL(sec_kn_register_notifier);

static inline void __decrease_used_event(struct sec_kn_mdldata *mdldata,
					 unsigned int event)
{
	__update_used_event(mdldata, event, false);
}

static inline int __unregister_notifier(struct sec_kn_mdldata *mdldata,
					struct notifier_block *nb,
					const unsigned int *events,
					const size_t nr_events)
{
	unsigned long flags;
	size_t i;
	int err;

	spin_lock_irqsave(&mdldata->lock, flags);

	for (i = 0; i < nr_events; i++)
		__decrease_used_event(mdldata, events[i]);

	err = raw_notifier_chain_unregister(&mdldata->list, nb);

	spin_unlock_irqrestore(&mdldata->lock, flags);

	return err;
}

int sec_kn_unregister_notifier(struct notifier_block *nb,
			       const unsigned int *events,
			       const size_t nr_events)
{
	struct sec_kn_mdldata *mdldata = sec_kn;

	return __unregister_notifier(mdldata, nb, events, nr_events);
}
EXPORT_SYMBOL_GPL(sec_kn_unregister_notifier);

static inline bool __is_used_event_locked(struct sec_kn_mdldata *mdldata,
					  unsigned int event_type,
					  unsigned int event)
{
	if (event_type != EV_KEY || event >= KEY_MAX)
		return false;

	return !!mdldata->used_event[event];
}

static void sec_kn_event(struct input_handle *handle, unsigned int event_type,
			 unsigned int event, int value)
{
	struct input_handler *handler = handle->handler;
	struct sec_kn_mdldata *mdldata =
		container_of(handler, struct sec_kn_mdldata, handler);
	struct sec_key_notifier_param param = {
		.keycode = event,
		.down = value,
	};

	spin_lock(&mdldata->lock);

	if (!__is_used_event_locked(mdldata, event_type, event)) {
		spin_unlock(&mdldata->lock);
		return;
	}

	raw_notifier_call_chain(&mdldata->list, 0, &param);

	spin_unlock(&mdldata->lock);
}

static int sec_kn_connect(struct input_handler *handler, struct input_dev *dev,
			  const struct input_device_id *id)
{
	struct input_handle *handle;
	int err;

	handle = kzalloc(sizeof(struct input_handle), GFP_KERNEL);
	if (!handle)
		return -ENOMEM;

	handle->dev = dev;
	handle->handler = handler;
	handle->name = "sec_key_notifier_handle";

	err = input_register_handle(handle);
	if (err)
		goto err_free_handle;

	err = input_open_device(handle);
	if (err)
		goto err_unregister_handle;

	return 0;

err_unregister_handle:
	input_unregister_handle(handle);
err_free_handle:
	kfree(handle);
	return err;
}

static void sec_kn_disconnect(struct input_handle *handle)
{
	input_close_device(handle);
	input_unregister_handle(handle);
	kfree(handle);
}

static int __init sec_kn_init(void)
{
	static const struct input_device_id dev_ids[] = {
		{
			.flags = INPUT_DEVICE_ID_MATCH_EVBIT,
			.evbit = { BIT_MASK(EV_KEY) },
		},
		{},
	};
	struct sec_kn_mdldata *mdldata;
	struct input_handler *handler;
	int err;

	mdldata = kzalloc(sizeof(*mdldata), GFP_KERNEL);
	if (!mdldata)
		return -ENOMEM;

	handler = &mdldata->handler;
	handler->event = sec_kn_event;
	handler->connect = sec_kn_connect;
	handler->disconnect = sec_kn_disconnect;
	handler->name = "sec_key_notifier";
	handler->id_table = dev_ids;

	err = input_register_handler(handler);
	if (err) {
		kfree(mdldata);
		return err;
	}

	spin_lock_init(&mdldata->lock);
	RAW_INIT_NOTIFIER_HEAD(&mdldata->list);

	sec_kn = mdldata;

	return 0;
}
#if IS_BUILTIN(CONFIG_SEC_KEY_NOTIFIER)
pure_initcall(sec_kn_init);
#else
module_init(sec_kn_init);
#endif

static void __exit sec_kn_exit(void)
{
	struct sec_kn_mdldata *mdldata = sec_kn;

	input_unregister_handler(&mdldata->handler);
}
module_exit(sec_kn_exit);

MODULE_AUTHOR("Samsung Electronics");
MODULE_DESCRIPTION("Atomic keyboard notifier");
MODULE_LICENSE("GPL v2");
