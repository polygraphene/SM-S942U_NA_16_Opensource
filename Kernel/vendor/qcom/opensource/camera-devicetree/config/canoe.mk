dtbo-$(CONFIG_ARCH_CANOE)   += canoe-camera.dtbo \
	alor-interposer-camera.dtbo \
	alor-interposer-camera-sensor-cdp.dtbo \
	alor-interposer-camera-sensor-mtp.dtbo \
	alor-interposer-camera-sensor-qrd.dtbo \
	alor-camera.dtbo

ifneq ($(filter m1q% npa1q%, $(PROJECT_NAME)),)
dtbo-$(CONFIG_ARCH_CANOE)   += canoe-camera-v2.dtbo \
	alor-interposer-camera-v2.dtbo \
	m1q/canoe-camera-sensor-m1q-r00.dtbo \
	m1q/canoe-camera-sensor-m1q-r01.dtbo \
	m1q/canoe-camera-sensor-m1q-r02.dtbo \
	m1q/canoe-camera-sensor-m1q-r03.dtbo \
	m1q/canoe-camera-sensor-m1q-r04.dtbo \
	m1q/canoe-camera-sensor-m1q-r05.dtbo \
	m1q/canoe-camera-sensor-m1q-r06.dtbo \
	m1q/canoe-camera-sensor-m1q-r07.dtbo \
	m1q/canoe-camera-sensor-m1q-r08.dtbo \
	m1q/canoe-camera-sensor-m1q-r09.dtbo \
	m1q/canoe-camera-sensor-m1q-r10.dtbo \
	m1q/canoe-camera-sensor-m1q-r11.dtbo \
	m1q/canoe-camera-sensor-m1q-r12.dtbo \
	m1q/canoe-camera-sensor-m1q-r13.dtbo \
	m1q/canoe-camera-sensor-m1q-r14.dtbo \
	m1q/canoe-camera-sensor-m1q-r15.dtbo \
	m1q/canoe-camera-sensor-m1q-r16.dtbo \
	m1q/canoe-camera-sensor-m1q-r17.dtbo \
	m1q/canoe-camera-sensor-m1q-r18.dtbo \
	m1q/canoe-camera-sensor-m1q-r19.dtbo \
	m1q/canoe-camera-sensor-m1q-r20.dtbo
else ifneq ($(filter m2q% npa2q%, $(PROJECT_NAME)),)
dtbo-$(CONFIG_ARCH_CANOE)   += canoe-camera-v2.dtbo \
	alor-interposer-camera-v2.dtbo \
	m2q/canoe-camera-sensor-m2q-r00.dtbo \
	m2q/canoe-camera-sensor-m2q-r01.dtbo \
	m2q/canoe-camera-sensor-m2q-r02.dtbo \
	m2q/canoe-camera-sensor-m2q-r03.dtbo \
	m2q/canoe-camera-sensor-m2q-r04.dtbo \
	m2q/canoe-camera-sensor-m2q-r05.dtbo \
	m2q/canoe-camera-sensor-m2q-r06.dtbo \
	m2q/canoe-camera-sensor-m2q-r07.dtbo \
	m2q/canoe-camera-sensor-m2q-r08.dtbo \
	m2q/canoe-camera-sensor-m2q-r09.dtbo \
	m2q/canoe-camera-sensor-m2q-r10.dtbo \
	m2q/canoe-camera-sensor-m2q-r11.dtbo \
	m2q/canoe-camera-sensor-m2q-r12.dtbo \
	m2q/canoe-camera-sensor-m2q-r13.dtbo \
	m2q/canoe-camera-sensor-m2q-r14.dtbo \
	m2q/canoe-camera-sensor-m2q-r15.dtbo \
	m2q/canoe-camera-sensor-m2q-r16.dtbo \
	m2q/canoe-camera-sensor-m2q-r17.dtbo \
	m2q/canoe-camera-sensor-m2q-r18.dtbo \
	m2q/canoe-camera-sensor-m2q-r19.dtbo \
	m2q/canoe-camera-sensor-m2q-r20.dtbo
else ifneq ($(filter m3q% npa3q%, $(PROJECT_NAME)),)
dtbo-$(CONFIG_ARCH_CANOE)   += canoe-camera-v2.dtbo \
	alor-interposer-camera-v2.dtbo \
	m3q/canoe-camera-sensor-m3q-r03.dtbo \
	m3q/canoe-camera-sensor-m3q-r04.dtbo \
	m3q/canoe-camera-sensor-m3q-r05.dtbo \
	m3q/canoe-camera-sensor-m3q-r06.dtbo \
	m3q/canoe-camera-sensor-m3q-r07.dtbo \
	m3q/canoe-camera-sensor-m3q-r08.dtbo \
	m3q/canoe-camera-sensor-m3q-r09.dtbo \
	m3q/canoe-camera-sensor-m3q-r10.dtbo \
	m3q/canoe-camera-sensor-m3q-r11.dtbo \
	m3q/canoe-camera-sensor-m3q-r12.dtbo \
	m3q/canoe-camera-sensor-m3q-r13.dtbo \
	m3q/canoe-camera-sensor-m3q-r14.dtbo \
	m3q/canoe-camera-sensor-m3q-r15.dtbo \
	m3q/canoe-camera-sensor-m3q-r16.dtbo \
	m3q/canoe-camera-sensor-m3q-r17.dtbo \
	m3q/canoe-camera-sensor-m3q-r18.dtbo \
	m3q/canoe-camera-sensor-m3q-r19.dtbo \
	m3q/canoe-camera-sensor-m3q-r20.dtbo
else ifneq ($(filter q8q%, $(PROJECT_NAME)),)
dtbo-$(CONFIG_ARCH_CANOE)   += canoe-camera-v2.dtbo \
	alor-interposer-camera-v2.dtbo \
	q8q/canoe-camera-sensor-q8q-r00.dtbo \
	q8q/canoe-camera-sensor-q8q-r01.dtbo \
	q8q/canoe-camera-sensor-q8q-r02.dtbo \
	q8q/canoe-camera-sensor-q8q-r03.dtbo \
	q8q/canoe-camera-sensor-q8q-r04.dtbo \
	q8q/canoe-camera-sensor-q8q-r05.dtbo \
	q8q/canoe-camera-sensor-q8q-r06.dtbo \
	q8q/canoe-camera-sensor-q8q-r07.dtbo \
	q8q/canoe-camera-sensor-q8q-r08.dtbo \
	q8q/canoe-camera-sensor-q8q-r09.dtbo \
	q8q/canoe-camera-sensor-q8q-r10.dtbo \
	q8q/canoe-camera-sensor-q8q-r11.dtbo \
	q8q/canoe-camera-sensor-q8q-r12.dtbo \
	q8q/canoe-camera-sensor-q8q-r13.dtbo \
	q8q/canoe-camera-sensor-q8q-r14.dtbo \
	q8q/canoe-camera-sensor-q8q-r15.dtbo
else ifneq ($(filter h8q%, $(PROJECT_NAME)),)
dtbo-$(CONFIG_ARCH_CANOE)   += canoe-camera-v2.dtbo \
	alor-interposer-camera-v2.dtbo \
	h8q/canoe-camera-sensor-h8q-r00.dtbo \
	h8q/canoe-camera-sensor-h8q-r01.dtbo \
	h8q/canoe-camera-sensor-h8q-r02.dtbo \
	h8q/canoe-camera-sensor-h8q-r03.dtbo \
	h8q/canoe-camera-sensor-h8q-r04.dtbo \
	h8q/canoe-camera-sensor-h8q-r05.dtbo \
	h8q/canoe-camera-sensor-h8q-r06.dtbo \
	h8q/canoe-camera-sensor-h8q-r07.dtbo \
	h8q/canoe-camera-sensor-h8q-r08.dtbo \
	h8q/canoe-camera-sensor-h8q-r09.dtbo \
	h8q/canoe-camera-sensor-h8q-r10.dtbo \
	h8q/canoe-camera-sensor-h8q-r11.dtbo \
	h8q/canoe-camera-sensor-h8q-r12.dtbo \
	h8q/canoe-camera-sensor-h8q-r13.dtbo \
	h8q/canoe-camera-sensor-h8q-r14.dtbo \
	h8q/canoe-camera-sensor-h8q-r15.dtbo
else
dtbo-$(CONFIG_ARCH_CANOE)   += canoe-camera-v2.dtbo \
	alor-interposer-camera-v2.dtbo \
	canoe-camera-sensor-mtp.dtbo \
	canoe-camera-sensor-cdp.dtbo \
	canoe-camera-sensor-qrd.dtbo \
	canoe-camera-sensor-hdk.dtbo \
	canoe-camera-sensor-rumi.dtbo \
	alor-camera-sensor-mtp.dtbo \
	alor-camera-sensor-cdp.dtbo \
	alor-camera-sensor-qrd.dtbo \
	alor-camera-sensor-mtp-peach.dtbo \
	alor-camera-sensor-rcm-peach.dtbo
endif
