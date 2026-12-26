/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * ICU 55 -> ICU 56 compatibility shim for stock SM-J106H (Android 6.0.1)
 * Samsung LSI Harrier GNSS HAL (/system/lib/hw/gps.default.so).
 */

#include <stdint.h>

extern void *ucnv_open_56(const char *converterName, int32_t *err);
extern void ucnv_close_56(void *converter);
extern void ucnv_convertEx_56(
        void *targetCnv,
        void *sourceCnv,
        char **target,
        const char *targetLimit,
        const char **source,
        const char *sourceLimit,
        uint16_t *pivotStart,
        uint16_t **pivotSource,
        uint16_t **pivotTarget,
        const uint16_t *pivotLimit,
        int8_t reset,
        int8_t flush,
        int32_t *pErrorCode);
extern void ucnv_setFromUCallBack_56(
        void *converter,
        const void *newAction,
        const void *newContext,
        const void **oldAction,
        const void **oldContext,
        int32_t *err);
extern void ucnv_setToUCallBack_56(
        void *converter,
        const void *newAction,
        const void *newContext,
        const void **oldAction,
        const void **oldContext,
        int32_t *err);
extern void UCNV_FROM_U_CALLBACK_STOP_56(
        const void *context,
        void *fromUArgs,
        const uint16_t *codeUnits,
        int32_t length,
        int32_t codePoint,
        int32_t reason,
        int32_t *err);
extern void UCNV_TO_U_CALLBACK_STOP_56(
        const void *context,
        void *toUArgs,
        const char *codeUnits,
        int32_t length,
        int32_t reason,
        int32_t *err);

void *ucnv_open_55(const char *converterName, int32_t *err) {
    return ucnv_open_56(converterName, err);
}

void ucnv_close_55(void *converter) {
    ucnv_close_56(converter);
}

void ucnv_convertEx_55(
        void *targetCnv,
        void *sourceCnv,
        char **target,
        const char *targetLimit,
        const char **source,
        const char *sourceLimit,
        uint16_t *pivotStart,
        uint16_t **pivotSource,
        uint16_t **pivotTarget,
        const uint16_t *pivotLimit,
        int8_t reset,
        int8_t flush,
        int32_t *pErrorCode) {
    ucnv_convertEx_56(
            targetCnv, sourceCnv, target, targetLimit,
            source, sourceLimit, pivotStart, pivotSource,
            pivotTarget, pivotLimit, reset, flush, pErrorCode);
}

void ucnv_setFromUCallBack_55(
        void *converter,
        const void *newAction,
        const void *newContext,
        const void **oldAction,
        const void **oldContext,
        int32_t *err) {
    ucnv_setFromUCallBack_56(converter, newAction, newContext, oldAction, oldContext, err);
}

void ucnv_setToUCallBack_55(
        void *converter,
        const void *newAction,
        const void *newContext,
        const void **oldAction,
        const void **oldContext,
        int32_t *err) {
    ucnv_setToUCallBack_56(converter, newAction, newContext, oldAction, oldContext, err);
}

void UCNV_FROM_U_CALLBACK_STOP_55(
        const void *context,
        void *fromUArgs,
        const uint16_t *codeUnits,
        int32_t length,
        int32_t codePoint,
        int32_t reason,
        int32_t *err) {
    UCNV_FROM_U_CALLBACK_STOP_56(context, fromUArgs, codeUnits, length, codePoint, reason, err);
}

void UCNV_TO_U_CALLBACK_STOP_55(
        const void *context,
        void *toUArgs,
        const char *codeUnits,
        int32_t length,
        int32_t reason,
        int32_t *err) {
    UCNV_TO_U_CALLBACK_STOP_56(context, toUArgs, codeUnits, length, reason, err);
}
