#
# Makefile for the Fingerprint sensor driver.
#

# Each configuration option enables a list of files.

ccflags-y := -Wformat

obj-$(CONFIG_SENSORS_QFS4008)	+= fingerprint_module.o fingerprint_qfsspi.o
fingerprint_module-$(CONFIG_SENSORS_QFS4008)	+= fingerprint_common.o fingerprint_common_ap.o qfs4008_common.o