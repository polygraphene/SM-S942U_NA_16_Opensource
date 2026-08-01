#ifndef SSC_SSR_REASON_H
#define SSC_SSR_REASON_H

void ssr_reason_call_back(char reason[], int len);
bool ssc_get_fssr_ignore(void);
#if IS_ENABLED(CONFIG_SEC_SENSORS_ONESHOT_CRASH)
void ssc_set_oneshot_crash_index(int new_val, int curr_val);
#endif
#endif  /* SSP_MOTOR_H */
